/*************************************************************
 * 文件名称: gm_hashtable.h
 * 文件功能: 定义哈希表的公共接口
 * 
 * 【模块概述】
 * 通过哈希表的存储，提高键值对的查询效率
 * 
 * 【使用说明】
 * 1. 哈希表需要初始化后才能进行操作
 * 2. 哈希表的遍历需要采用迭代器，迭代器需要初始化后才能使用
 * 
 * 【注意事项】
 * 1. 哈希冲突采用链地址法解决
 * 2. 内存池的大小需要按需设置
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __GM_HASHTABLE_H__
#define __GM_HASHTABLE_H__

#include "gm_utils.h"
#include "gm_region.h"

// 哈希节点
typedef struct hash_entry
{
    gm_char_t *key;             // 索引
    gm_void_t *value;           // 值
    struct hash_entry *next;    // 链地址法
} hash_entry_t;

// 哈希表
typedef struct hashtable
{
    gm_size_t count;            // 数量
    gm_size_t bucket_size;      // 桶的数量
    hash_entry_t **buckets;     // 桶数组地址
    gm_region_t *pool;          // 内存池
} gm_hashtable_t;

// 哈希表迭代器
typedef struct hashtable_iterator
{
    gm_hashtable_t *ht;         // 哈希表
    gm_size_t current_buckets;  // 当前桶的下标
    hash_entry_t *current_entry;// 哈希节点
} gm_hashtable_iterator_t;


GM_PUBLIC gm_hashtable_t* gm_hashtable_create(gm_size_t bucket_size, gm_size_t pool_size);
GM_PUBLIC gm_bool_t gm_hashtable_destroy(gm_hashtable_t *ht);
GM_PUBLIC gm_bool_t gm_hashtable_put(gm_hashtable_t *ht, gm_char_t *key, gm_void_t *value);
GM_PUBLIC gm_bool_t gm_hashtable_get(gm_hashtable_t *ht, gm_char_t *key, gm_void_t **value);
GM_PUBLIC gm_bool_t gm_hashtable_remove(gm_hashtable_t *ht, gm_char_t *key);


GM_PUBLIC gm_hashtable_iterator_t* gm_hashtable_iterator_create(gm_hashtable_t *ht);
GM_PUBLIC gm_bool_t gm_hashtable_iterator_next(gm_hashtable_iterator_t *it,
    gm_char_t **key, gm_void_t **value);
GM_PUBLIC gm_bool_t gm_hashtable_iterator_destroy(gm_hashtable_iterator_t *it);


#endif /* __GM_HASHTABLE_H__ */
