/**********************************************************
 * 文件名称: symbol_table.c
 * 文件功能: 符号表的具体实现
 * 
 * 【实现概述】
 * 1. 添加新的符号时，需要在当前作用域中先查找符号是否重定义
 * 2. 查找符号时，先从当前作用域逐级往上查
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 符号表条目的分配采用内存池
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


// 符号表
#include "symbol_table.h"


GM_LOCAL symbol_table_t *g_symbol_table = GM_NULL;

// 符号表专属内存池分配
GM_LOCAL gm_void_t* symbol_table_alloc(gm_size_t size)
{
    return gm_region_alloc(g_symbol_table->pool, size);
}


// 创建全局作用域
GM_PUBLIC scope* create_global_scope(gm_char_t *scope_name)
{
    scope *s = (scope*)symbol_table_alloc(sizeof(scope));
    if(GM_NULL == s)
    {
        GM_DEBUG(SYMBOL_TAG, "s symbol_table_alloc fail\n");
        return GM_NULL;
    }

    s->count = 0;
    s->level = 0;
    s->parent = GM_NULL;
    s->scope_name = scope_name;
    s->is_valid = GM_TRUE;      // 全局作用域一直都生效
    s->symbol = scope_alloc_symbol_entry(s);

    return s;
}

// 创建局部作用域
GM_PUBLIC scope* create_local_scope(scope *parent, gm_char_t *scope_name)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == parent, GM_NULL);

    scope *s = (scope*)symbol_table_alloc(sizeof(scope));
    if(GM_NULL == s)
    {
        GM_DEBUG(SYMBOL_TAG, "s GM_MALLOC fail\n");
        return GM_NULL;
    }

    s->count = 0;
    s->level = parent->level + 1;
    s->parent = parent;
    s->scope_name = scope_name;
    s->is_valid = GM_FALSE;
    s->symbol = scope_alloc_symbol_entry(s);

    return s;
}

// 进入新的作用域
GM_PUBLIC scope* enter_new_scope(scope *parent, gm_char_t *name)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == parent, GM_NULL);

    scope *new_scope = create_local_scope(parent, name);
    if(GM_NULL == new_scope)
    {
        GM_DEBUG(SYMBOL_TAG, "create_local_scope fail\n");
        return GM_NULL;
    }

    new_scope->is_valid = GM_TRUE;

    return new_scope;
}

// 退出当前作用域
GM_PUBLIC gm_bool_t exit_current_scope(scope *s)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == s, GM_FALSE);

    s->is_valid = GM_FALSE;

    return GM_TRUE;
}

// 从当前作用域中分配一个符号条目空间
GM_PUBLIC symbol_entry* scope_alloc_symbol_entry(scope* scope)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == scope, GM_NULL);

    symbol_entry *entry = GM_NULL;
    entry = (symbol_entry*)symbol_table_alloc(sizeof(symbol_entry));
    if(GM_NULL == entry)
    {
        GM_DEBUG(SYMBOL_TAG, "entry symbol_table_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)entry, 0, sizeof(symbol_entry));
    gm_list_init(&(entry->list));

    return entry;
}

// 从当前作用域中创建一个符号条目
GM_PUBLIC symbol_entry* scope_create_symbol_entry(scope* scope,
    gm_char_t *name, SYMBOL_TYPE_E type, gm_void_t *data, gm_size_t size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == scope, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == data, GM_NULL);

    symbol_entry *entry = scope_alloc_symbol_entry(scope);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SYMBOL_TAG, "entry scope_alloc_symbol_entry fail\n");
        return GM_NULL;
    }

    entry->name = name;
    entry->symbol_type = type;
    entry->data = data;
    entry->size = size;


    return entry;
}

// 设置符号变量的类型
GM_PUBLIC gm_bool_t scope_set_var_type(symbol_entry *entry, SYMBOL_TYPE_E type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == entry, GM_FALSE);

    if(SYMBOL_TMP_VAR != entry->symbol_type)
    {
        return GM_FALSE;
    }

    entry->symbol_type = type;

    return GM_TRUE;
}

// 在作用域查找符号
GM_PUBLIC symbol_entry* scope_find_symbol(scope *s, gm_char_t *name)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == s, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == name, GM_NULL);

    gm_list_t *pos = GM_NULL;
    symbol_entry *entry = GM_NULL;
    scope *find_scope = GM_NULL;

    find_scope = s;

    for(gm_int32_t level = find_scope->level; level >= 0; level--)
    {
        if(find_scope->is_valid)
        {
            gm_list_for_each(pos, &(find_scope->symbol->list))
            {
                entry = gm_list_entry(pos, symbol_entry, list);
                if(entry)
                {
                    if(!GM_STRCMP(name, entry->name))
                    {
                        GM_DEBUG(SYMBOL_TAG, "find '%s' in scope %d\n", name, level);
                        return entry;
                    }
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
    GM_PUBLIC_PARAM_CHECK(GM_NULL == s, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == name, GM_NULL);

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
                GM_DEBUG(SYMBOL_TAG, "find '%s' in current scope %d\n", name, find_scope->level);
                return entry;
            }
        }
    }

    return GM_NULL;
}

// 检查在当前作用域是否重定义
GM_PUBLIC gm_bool_t check_is_redefinition(scope *s, gm_char_t *name)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == s, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == name, GM_FALSE);

    symbol_entry *entry = current_scope_find_symbol(s, name);
    if(entry)
    {
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 在当前作用域添加符号
GM_PUBLIC gm_bool_t scope_add_symbol_entry(scope *s, symbol_entry *entry)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == s, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == entry, GM_FALSE);

    s->count++;
    gm_list_insert_tail(&(s->symbol->list), &(entry->list));
    return GM_TRUE;
}

// 获取符号类型的大小，未完善
GM_PUBLIC gm_size_t scope_get_symbol_size(symbol_entry *entry)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == entry, 0);

    if(SYMBOL_FUNC == entry->symbol_type)
    {
        // 函数返回地址的大小
        return 4;
    }

    // return entry->data.var->var_type->type_size;
    return 4;
}

// 符号表收入一个符号
GM_PUBLIC gm_bool_t symbol_table_collect_symbol(symbol_table_t *t,
    gm_char_t *name, SYMBOL_TYPE_E type, gm_void_t *data, gm_size_t size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == t, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == name, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == data, GM_FALSE);

    if(SYMBOL_TMP_VAR == type)
    {
        if(t->global == t->current)
        {
            type = SYMBOL_GLOBAL_VAR;
        }
        // TODO: 待区分参数变量，不过语法识别时参数变量不走这里
        else
        {
            type = SYMBOL_FUNC_LOCAL_VAR;
        }
    }

    symbol_entry *entry = GM_NULL;
    entry = scope_create_symbol_entry(t->current, name, type, data, size);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SYMBOL_TAG, "scope_create_symbol_entry fail\n");
        return GM_NULL;
    }

    scope_add_symbol_entry(t->current, entry);

    return GM_TRUE;
}

// 初始化符号表
GM_PUBLIC symbol_table_t* symbol_table_init(gm_char_t *name, gm_size_t size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == name, GM_NULL);

    if(g_symbol_table)
    {
        return g_symbol_table;
    }

    g_symbol_table = (symbol_table_t*)GM_MALLOC(sizeof(symbol_table_t));
    if(GM_NULL == g_symbol_table)
    {
        GM_DEBUG(SYMBOL_TAG, "table GM_MALLOC fail\n");
        return GM_NULL;
    }

    g_symbol_table->pool = gm_region_create(size);
    if(GM_NULL == g_symbol_table->pool)
    {
        GM_DEBUG(SYMBOL_TAG, "g_symbol_table->pool create fail\n");
        return GM_NULL;
    }

    g_symbol_table->global = create_global_scope(name);
    g_symbol_table->current = g_symbol_table->global;

    return g_symbol_table;
}

// 销毁符号表
GM_PUBLIC gm_bool_t symbol_table_destroy(symbol_table_t *t)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == t, GM_FALSE);

    gm_region_destroy(t->pool);
    t->current = GM_NULL;
    t->global = GM_NULL;
    t = GM_NULL;

    return GM_TRUE;
}
