

#include "preprocessor.h"
// 对预处理指令集进行处理


GM_LOCAL dir_keyword_t g_dir_keyword[DIR_MAX] = 
{
    {DIR_DEFINE, "define"},
    {DIR_UNDEF, "undef"},
    {DIR_IF, "if"},
    {DIR_ELIF, "elif"},
    {DIR_ELSE, "else"},
    {DIR_IFDEF, "ifdef"},
    {DIR_IFNDEF, "ifndef"},
    {DIR_ENDIF, "endif"},
    {DIR_INCLUDE, "include"},
};

GM_PUBLIC DIR_TYPE_E check_directive_keyword(gm_char_t *str, gm_size_t len)
{
    GM_PARAM_CHECK(GM_NULL == str, DIR_NONE);

    // 优化处理：长度超过目前所有预处理关键字，说明语法错误
    if(len > 7)
    {
        return DIR_NONE;
    }

    for(gm_size_t i = 0; i < DIR_MAX; i++)
    {
        if(0 == GM_STRNCMP(str, g_dir_keyword[i].keyword, len))
        {
            // 找到匹配的关键字
            return g_dir_keyword[i].type;
        }
    }

    // 没有找到匹配的关键字
    return DIR_NONE;
}

GM_PUBLIC cond_compile_node* cond_compile_get_top(cond_compile_t *cc)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_NULL);

    return cc->top;
}


GM_PUBLIC gm_bool_t cond_compile_top_isempty(cond_compile_t *cc)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    return cc->depth == 0;
}

GM_PUBLIC gm_bool_t cond_compile_current_is_active(cond_compile_t *cc)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_TRUE);

    if(GM_NULL ==  cc->top || 0 == cc->depth)
    {
        return GM_TRUE;
    }

    for(cond_compile_node *n = cc->top; n; n = n->prev)
    {
        // 任何一层不活跃，整个块就不活跃，综合嵌套层考虑
        if(GM_FALSE == n->is_active)
        {
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t cond_compile_push_node(cond_compile_t *cc,
    COND_COMPILE_E type, gm_size_t line, gm_bool_t is_active,
    gm_bool_t seen_true, gm_bool_t in_else_branch)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    cond_compile_node *node = GM_NULL;
    node = (cond_compile_node*)gm_region_alloc(cc->pool, sizeof(cond_compile_node));
    if(GM_NULL == node)
    {
        GM_DEBUG(DIR_TAG, "node gm_region_alloc fail\n");
        return GM_FALSE;
    }

    node->type = type;
    node->line = line;
    node->is_active = is_active;
    node->seen_true = seen_true;
    node->in_else_branch = in_else_branch;


    // 压栈
    node->prev = cc->top;
    cc->top = node;
    cc->depth++;

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t cond_compile_pop_node(cond_compile_t *cc)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    if(cc->depth)
    {
        cc->top = cc->top->prev;
        cc->depth--;
    }

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t cond_compile_is_acitve(cond_compile_t *cc)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_TRUE);

    if(GM_NULL == cc->top && 0 == cc->depth)
    {
        return GM_TRUE;
    }

    for(cond_compile_node *n = cc->top; n; n = n->prev)
    {
        if(GM_FALSE == n->is_active)
        {
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}



GM_PUBLIC cond_compile_t* cond_compile_create(gm_size_t size)
{
    cond_compile_t *cc = GM_NULL;
    cc = (cond_compile_t*)GM_MALLOC(sizeof(cond_compile_t));
    if(GM_NULL == cc)
    {
        GM_DEBUG(DIR_TAG, "cc GM_MALLOC fail\n");
        return GM_NULL;
    }

    cc->pool = gm_region_create(size);
    if(GM_NULL == cc->pool)
    {
        GM_DEBUG(DIR_TAG, "cc->pool gm_region_create fail\n");
        GM_FREE(cc);
        return GM_NULL;
    }

    cc->depth = 0;
    cc->top = GM_NULL;

    return cc;
}

GM_PUBLIC gm_bool_t cond_compile_destroy(cond_compile_t *cc)
{
    GM_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    gm_region_destroy(cc->pool);
    GM_FREE(cc);
    cc = GM_NULL;

    return GM_TRUE;
}


