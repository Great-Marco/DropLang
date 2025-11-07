
// 符号表
#include "semantic.h"


// 创建全局作用域
GM_PUBLIC scope* create_global_scope(gm_char_t *scope_name)
{
    scope *s = GM_NULL;

    s = (scope*)GM_MALLOC(sizeof(scope));
    if(GM_NULL == s)
    {
        GM_DEBUG(SMTC_TAG, "s GM_MALLOC fail\n");
        return GM_NULL;
    }

    s->count = 0;
    s->level = 0;
    s->parent = GM_NULL;
    s->scope_name = scope_name;
    s->node_pool = gm_region_create(REGION_SIZE);
    s->symbol = scope_alloc_symbol_entry(s);

    return s;
}

// 创建局部作用域
GM_PUBLIC scope* create_local_scope(scope *parent, gm_char_t *scope_name)
{
    GM_PARAM_CHECK(GM_NULL == parent, GM_NULL);
    scope *s = GM_NULL;

    s = (scope*)GM_MALLOC(sizeof(scope));
    if(GM_NULL == s)
    {
        GM_DEBUG(SMTC_TAG, "s GM_MALLOC fail\n");
        return GM_NULL;
    }

    s->count = 0;
    s->level = parent->level + 1;
    s->parent = parent;
    s->scope_name = scope_name;
    s->node_pool = gm_region_create(REGION_SIZE);
    s->symbol = scope_alloc_symbol_entry(s);

    return s;
}

// 进入新的作用域
GM_PUBLIC scope* enter_new_scope(scope *s, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_NULL);

    scope *new_scope = GM_NULL;
    new_scope = create_local_scope(s, name);
    if(GM_NULL == new_scope)
    {
        GM_DEBUG(SMTC_TAG, "create_local_scope fail\n");
        return GM_NULL;
    }

    return new_scope;
}


// 退出当前作用域
GM_PUBLIC gm_bool_t exit_current_scope(scope *s)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_FALSE);

    gm_region_destroy(s->node_pool);
    GM_MEMSET((gm_void_t*)s, 0, sizeof(scope));

    return GM_TRUE;
}

// 初始化符号表
GM_PUBLIC symbol_table* symbol_table_init(gm_void_t)
{
    symbol_table *table = GM_NULL;

    table = (symbol_table*)GM_MALLOC(sizeof(symbol_table*));
    if(GM_NULL == table)
    {
        GM_DEBUG(SMTC_TAG, "table GM_MALLOC fail\n");
        return GM_NULL;
    }

    table->global = create_global_scope(GLOBAL_SCOPE_NAME);
    table->current = table->global;

    return table;
}


GM_PUBLIC symbol_entry* scope_alloc_symbol_entry(scope* scope)
{
    GM_PARAM_CHECK(GM_NULL == scope, GM_NULL);

    symbol_entry *entry = GM_NULL;
    entry = (symbol_entry*)gm_region_alloc(scope->node_pool, sizeof(symbol_entry));

    if(entry)
    {
        gm_list_init(&(entry->list));
    }

    return entry;
}

// 在作用域查找符号
GM_PUBLIC symbol_entry* scope_find_symbol(scope *s, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);

    gm_list_t *pos = GM_NULL;
    symbol_entry *entry = GM_NULL;
    scope *find_scope = GM_NULL;

    find_scope = s;

    for(gm_int32_t level = find_scope->level; level >= 0; level--)
    {
        gm_list_for_each(pos, &(find_scope->symbol->list))
        {
            entry = gm_list_entry(pos, symbol_entry, list);
            if(entry)
            {
                if(!GM_STRCMP(name, entry->name))
                {
                    GM_DEBUG(SMTC_TAG, "find '%s' in scope %d\n", name, level);
                    return entry;
                }
            }
        }
        // 逐级作用域往上查
        find_scope = find_scope->parent;
    }

    return GM_NULL;
}

// 在当前作用域查找符号
GM_PUBLIC symbol_entry* current_scope_find_symbol(scope* s, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);

    gm_list_t *pos = GM_NULL;
    symbol_entry *entry = GM_NULL;
    scope *find_scope = GM_NULL;

    find_scope = s;
    gm_list_for_each(pos, &(find_scope->symbol->list))
    {
        entry = gm_list_entry(pos, symbol_entry, list);
        if(entry)
        {
            if(!GM_STRCMP(name, entry->name))
            {
                GM_DEBUG(SMTC_TAG, "find '%s' in current scope %d\n", name, find_scope->level);
                return entry;
            }
        }
    }

    return GM_NULL;
}

// 检查在当前作用域是否重定义
GM_PUBLIC gm_bool_t check_redefinition(scope *s, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == name, GM_FALSE);

    symbol_entry *entry = GM_NULL;
    entry = current_scope_find_symbol(s, name);
    if(entry)
    {
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 在当前作用域添加符号
GM_PUBLIC gm_bool_t scope_add_symbol(scope *s, symbol_entry *entry)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == entry, GM_FALSE);

    gm_list_insert_tail(&(s->symbol->list), &(entry->list));
    return GM_TRUE;
}