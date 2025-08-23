#ifndef __GM_STRING_H__
#define __GM_STRING_H__

#include "utils.h"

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

}STRING_SIZE_CLASS_E;


// 字符串块结构
typedef struct string_block
{
    gm_size_t cur_num;          // 当前节点数量
    gm_size_t capacity;         // 容量，总节点数
    gm_size_t node_size;        // 每个内存节点的大小

    gm_uint8_t *memory;         // 内存起始地址
    gm_uint8_t *next_alloc;     // 下一次可以直接分配的地址
    struct string_block *next;  // 指向下一个大的内存块
}gm_string_block_t;


// 大字符串结构
typedef struct large_string
{
    gm_uint8_t *memory;         // 分配的内存
    struct large_string *next;  // 指向下一个大字符串
}gm_large_string_t;

// 字符串列表结构
typedef struct string_list
{
    gm_large_string_t* large_strings;   // 大字符串链表头
    gm_string_block_t* blocks[STRING_SIZE_CLASS_MAX];    // 每个大小类的块链表头
}gm_string_list_t;



GM_PUBLIC gm_string_list_t* gm_string_list_create(void);

GM_PUBLIC gm_bool_t gm_string_list_destroy(gm_string_list_t *list);

GM_PUBLIC gm_uint8_t* gm_string_list_alloc(gm_string_list_t *list, gm_size_t size);

gm_int32_t gm_debug_string(void);

#endif /* __GM_STRING_H__ */


