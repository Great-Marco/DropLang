/**********************************************************
 * 文件名称: gm_hashtable.c
 * 文件功能: 哈希表和其迭代器的具体实现
 * 
 * 【实现概述】
 * 1. 对应传入的字符串，通过计算其哈希值后，存放到对应的数组中
 * 
 * 【核心算法】
 * 1. 看对应的注释
 * 
 * 【性能考虑】
 * 1. 哈希节点的空间采用内存池进行分配
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#include "gm_hashtable.h"

// 简单字符串哈希函数
GM_LOCAL gm_uint32_t string_hash(gm_char_t *key)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, 0);

    gm_uint32_t hash = 5381;
    gm_int32_t c;

    while ((c = *key++))
    {
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

// 在哈希表中添加一条数据
GM_PUBLIC gm_bool_t gm_hashtable_put(gm_hashtable_t *ht, gm_char_t *key, gm_void_t *value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ht, GM_FALSE);

    gm_uint32_t hash = string_hash(key) % ht->bucket_size;
    hash_entry_t *entry = ht->buckets[hash];
    hash_entry_t *p = GM_NULL;
    // 检查是否重复
    for(p = entry; p; p = p->next)
    {
        if(0 == GM_STRCMP(p->key, key))
        {
            p->value = value;
            return GM_TRUE;
        }
    }

    // 增加新的哈希条目
    p = (hash_entry_t*)gm_region_alloc(ht->pool, sizeof(hash_entry_t));
    if(GM_NULL == p)
    {
        GM_DEBUG(UTILS_TAG, "p gm_region_alloc fail\n");
        return GM_FALSE;
    }

    p->key = key;
    p->value = value;
    p->next = ht->buckets[hash];
    ht->buckets[hash] = p;
    ht->count++;

    return GM_TRUE;
}

// 从哈希表中获取对应的数据
GM_PUBLIC gm_bool_t gm_hashtable_get(gm_hashtable_t *ht, gm_char_t *key, gm_void_t **value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ht, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    gm_uint32_t hash = string_hash(key) % ht->bucket_size;
    hash_entry_t *entry = ht->buckets[hash];

    for(hash_entry_t *p = entry; p; p = p->next)
    {
        if(0 == GM_STRCMP(p->key, key))
        {
            *value = p->value;
            return GM_TRUE;
        }
    }

    return GM_FALSE;
}

// 从哈希表中移除对应的数据
GM_PUBLIC gm_bool_t gm_hashtable_remove(gm_hashtable_t *ht, gm_char_t *key)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ht, GM_FALSE);
    gm_uint32_t hash = string_hash(key) % ht->bucket_size;
    hash_entry_t *entry = ht->buckets[hash];
    hash_entry_t *prev = GM_NULL;

    for(hash_entry_t *p = entry; p; p = p->next)
    {
        if(0 == GM_STRCMP(p->key, key))
        {
            if(prev)
            {
                prev->next = p->next;
            }
            else
            {
                ht->buckets[hash] = p->next;
            }

            ht->count--;
            return GM_TRUE;
        }

        prev = p;
    }

    return GM_FALSE;
}


// 创建哈希表
GM_PUBLIC gm_hashtable_t* gm_hashtable_create(gm_size_t bucket_size, gm_size_t pool_size)
{
    gm_hashtable_t *ht = GM_NULL;
    ht = (gm_hashtable_t*)GM_MALLOC(sizeof(gm_hashtable_t));
    if(GM_NULL == ht)
    {
        GM_DEBUG(UTILS_TAG, "ht GM_MALLOC fail\n");
        return GM_NULL;
    }

    ht->buckets = (hash_entry_t**)GM_MALLOC(sizeof(hash_entry_t*) * bucket_size);
    if(GM_NULL == ht->buckets)
    {
        GM_DEBUG(UTILS_TAG, "ht->buckets GM_MALLOC fail\n");
        GM_FREE(ht);
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)ht->buckets, 0, sizeof(hash_entry_t*) * bucket_size);

    ht->pool = gm_region_create(pool_size);
    if(ht->pool == GM_NULL)
    {
        GM_DEBUG(UTILS_TAG, "ht->pool gm_region_create fail\n");
        GM_FREE(ht->buckets);
        GM_FREE(ht);
        return GM_NULL;
    }

    ht->count = 0;
    ht->bucket_size = bucket_size;

    return ht;
}

// 销毁哈希表
GM_PUBLIC gm_bool_t gm_hashtable_destroy(gm_hashtable_t *ht)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ht, GM_FALSE);

    gm_region_destroy(ht->pool);
    GM_FREE(ht->buckets);
    GM_FREE(ht);
    ht = GM_NULL;

    return GM_TRUE;
}


GM_PUBLIC gm_hashtable_iterator_t* gm_hashtable_iterator_create(gm_hashtable_t *ht)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ht, GM_NULL);

    gm_hashtable_iterator_t *it = GM_NULL;
    it = (gm_hashtable_iterator_t*)GM_MALLOC(sizeof(gm_hashtable_iterator_t));
    if(GM_NULL == it)
    {
        GM_DEBUG(UTILS_TAG, "it GM_MALLOC fail\n");
        return GM_NULL;
    }

    it->ht = ht;
    it->current_buckets = 0;
    it->current_entry = GM_NULL;

    // 寻找第一个非空的桶
    for(; it->current_buckets < ht->bucket_size &&
        !ht->buckets[it->current_buckets];
        it->current_buckets++);

    // 如果找到了非空桶，设置当前条目为该桶的第一个条目
    if(it->current_buckets < ht->bucket_size)
    {
        it->current_entry = ht->buckets[it->current_buckets];
    }

    return it;
}


GM_PUBLIC gm_bool_t gm_hashtable_iterator_next(gm_hashtable_iterator_t *it,
    gm_char_t **key, gm_void_t **value)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == it, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == key, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    // 如果当前条目为空，说明需要找下一个桶
    if(GM_NULL == it->current_entry)
    {
        it->current_buckets++;

        for(; it->current_buckets < it->ht->bucket_size &&
            !it->ht->buckets[it->current_buckets];
            it->current_buckets++);

        // 遍历完成了
        if(it->current_buckets >= it->ht->bucket_size)
        {
            return GM_FALSE;
        }

        // 设置新桶的第一个条目为当前条目
        it->current_entry = it->ht->buckets[it->current_buckets];
    }

    // 返回当前条目的键值
    *key = it->current_entry->key;
    *value = it->current_entry->value;

    // 移动到当前桶的下一个条目
    it->current_entry = it->current_entry->next;

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t gm_hashtable_iterator_destroy(gm_hashtable_iterator_t *it)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == it, GM_FALSE);

    GM_FREE(it);
    return GM_TRUE;
}