/**********************************************************
 * 文件名称: marco.c
 * 文件功能: 宏表的具体实现
 * 
 * 【实现概述】
 * 1. 用哈希表来存储宏
 * 2. 记录宏时，先从哈希表中查找，查找不到就记录，否则就是重定义
 * 3. 移除宏时，先从哈希表中查找，查找到就删除，否则就是错误
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 采用哈希表存储宏
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#include "macro.h"


// 检查宏是否重定义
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

// 获取宏的值
GM_PUBLIC gm_bool_t get_macro_value(macro_t *macro, gm_char_t *key, macro_node_t **value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    return gm_hashtable_get(macro->ht, key, value);
}

// 添加宏到宏表中
GM_PUBLIC gm_bool_t add_macro(macro_t *macro, gm_char_t *key, macro_node_t *value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    gm_bool_t status = gm_hashtable_put(macro->ht, key, value);
    if(GM_FALSE == status)
    {
        // GM_DEBUG(MACRO_TAG, "gm_hashtable_put fail\n");
        return GM_FALSE;
    }

    macro->count++;

    return status;
}

// 从宏表中移除宏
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

// 宏表初始化
GM_PUBLIC gm_bool_t macro_table_init(macro_t *macro)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);

    // 哈希表的简单初始化，需要仔细设置参数
    macro->ht = gm_hashtable_create(32, 1024);
    if(GM_NULL == macro->ht)
    {
        GM_DEBUG(MACRO_TAG, "macro->ht gm_hashtable_create fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}

// 释放宏表
GM_PUBLIC gm_bool_t macro_table_deinit(macro_t *macro)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == macro, GM_FALSE);

    if(macro->ht)
    {
        gm_hashtable_destroy(macro->ht);
    }

    return GM_TRUE;
}
