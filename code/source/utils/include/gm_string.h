/*************************************************************
 * 文件名称: gm_string.h
 * 文件功能: 定义字符串驻留表的公共接口
 * 
 * 【模块概述】
 * 通过提供对外字符串的操作接口，实现高效字符串的存储和查询
 * 
 * 【使用说明】
 * 1. 使用gm_string_table_strdup() 复制字符串
 * 2，使用gm_string_table_find() 查找字符串
 * 
 * 【注意事项】
 * 1. 对于较小的字符串集，不建议使用字符串驻留表
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __GM_STRING_H__
#define __GM_STRING_H__

#include "gm_utils.h"
#include "gm_region.h"

// 存储类型标志
#define STORAGE_EMBEDDED                0
#define STORAGE_POINTER                 1

// 采用 FNV-1a哈希函数的临界值
#define MAX_HASH_LENGTH                 128

// 哈希表中一个条目嵌入存储的字符串长度
#define MAX_EMBEDDED_LENGTH             8

// 哈希表的数组大小
#define STRING_HASH_TABLE_SIZE          1024

// 大字符串临界值
#define BIG_STRING_BOUNDARY_VALUE       128


// 字符串大小类别枚举
typedef enum
{
    STRING_SIZE_CLASS_START = -1,

    STRING_SIZE_CLASS_1_7 = 0,
    STRING_SIZE_CLASS_8_15,
    STRING_SIZE_CLASS_16_23,
    STRING_SIZE_CLASS_24_31,
    STRING_SIZE_CLASS_32_63,
    STRING_SIZE_CLASS_64_127,
    STRING_SIZE_CLASS_128_511,

    STRING_SIZE_CLASS_MAX,

    STRING_SIZE_CLASS_ALIGN_MAX = 1024      // 专门用来对齐

} STRING_SIZE_CLASS_E;


// 字符串块结构
typedef struct string_block
{
    gm_size_t cur_num;          // 当前节点数量
    gm_size_t capacity;         // 容量，总节点数
    gm_size_t node_size;        // 每个内存节点的大小

    gm_uint8_t *memory;         // 内存起始地址
    gm_uint8_t *next_alloc;     // 下一次可以直接分配的地址
    struct string_block *next;  // 指向下一个大的内存块
} gm_string_block_t;


// 字符串哈希表
typedef struct string_hash
{
    gm_uint32_t hash_value;         // 哈希值
    gm_uint16_t length;             // 字符串长度
    gm_uint8_t storage;             // 存储结构标志位

    union store
    {
        gm_uint8_t *str_ptr;        // 存储字符串地址
        gm_char_t embedded[MAX_EMBEDDED_LENGTH];    // 存储整个字符串
    };

    struct string_hash *next;       // 下一个哈希冲突条目
} gm_string_hash_t;


// 大字符串结构
typedef struct large_string
{
    gm_uint8_t *memory;         // 分配的内存
    struct large_string *next;  // 指向下一个大字符串
} gm_large_string_t;



// 字符串驻留表结构
typedef struct string_table
{
    gm_region_t* region_strings;        // 小字符串区域头
    gm_large_string_t* large_strings;   // 大字符串链表头
    gm_string_hash_t* hash_table[STRING_HASH_TABLE_SIZE]; // 哈希表
} gm_string_table_t;



GM_PUBLIC gm_string_table_t* gm_string_table_create(void);
GM_PUBLIC gm_bool_t gm_string_table_destroy(gm_string_table_t *table);
GM_PUBLIC gm_uint8_t* gm_string_table_alloc(gm_string_table_t *table, gm_size_t size);
GM_PUBLIC gm_uint8_t* gm_string_table_strdup
    (gm_string_table_t *table, gm_char_t *string, gm_int32_t length);

GM_PUBLIC gm_uint8_t* gm_string_table_find
    (gm_string_table_t *table, gm_char_t *string, gm_int32_t length);

gm_int32_t gm_debug_string(void);

#endif /* __GM_STRING_H__ */
