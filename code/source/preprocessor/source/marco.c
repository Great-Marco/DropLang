
// 对预处理的宏进行处理

#include "macro.h"



GM_PUBLIC gm_bool_t check_macro_is_redefine(macro_t *macro, gm_char_t *key)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);

    gm_char_t *value = GM_NULL;
    gm_bool_t status = GM_FALSE;
    status = (gm_char_t*)gm_hashtable_get(macro->ht, key, &value);
    if(GM_FALSE == status)
    {
        GM_DEBUG(MACRO_TAG, "gm_hashtable_get fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t get_macro_value(macro_t *macro, gm_char_t *key, macro_node_t **value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    return gm_hashtable_get(macro->ht, key, value);
}


GM_PUBLIC gm_bool_t add_macro(macro_t *macro, gm_char_t *key, macro_node_t *value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    status = gm_hashtable_put(macro->ht, key, value);
    if(GM_FALSE == status)
    {
        // GM_DEBUG(MACRO_TAG, "gm_hashtable_put fail\n");
        return GM_FALSE;
    }

    macro->count++;

    return status;
}


GM_PUBLIC gm_bool_t remove_macro(macro_t *macro, gm_char_t *key)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    status = gm_hashtable_remove(macro->ht, key);
    if(GM_FALSE == status)
    {
        // GM_DEBUG(MACRO_TAG, "gm_hashtable_remove fail\n");
        return GM_FALSE;
    }

    macro->count--;

    return GM_TRUE;
}

GM_PUBLIC gm_bool_t macro_table_init(macro_t *macro)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);

    macro->ht = gm_hashtable_create(32, 1024);
    if(GM_NULL == macro->ht)
    {
        GM_DEBUG(MACRO_TAG, "macro->ht gm_hashtable_create fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}


GM_PUBLIC macro_t* macro_table_create(gm_void_t)
{
    macro_t *m = GM_NULL;
    m = (macro_t*)GM_MALLOC(sizeof(macro_t));
    if(GM_NULL ==  m)
    {
        GM_DEBUG(MACRO_TAG, "m GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)m, 0, sizeof(macro_t));

    m->ht = gm_hashtable_create(32, 1024);
    if(GM_NULL == m->ht)
    {
        GM_DEBUG(MACRO_TAG, "m->ht gm_hashtable_create fail\n");
        GM_FREE(m);
        return GM_NULL;
    }

    return m;
}


GM_PUBLIC gm_bool_t macro_table_deinit(macro_t *macro)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);

    if(macro->ht)
    {
        gm_hashtable_destroy(macro->ht);
    }

    return GM_TRUE;
}
