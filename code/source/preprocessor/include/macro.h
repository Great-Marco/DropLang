/*************************************************************
 * 文件名称: macro.h
 * 文件功能: 宏表的公共接口
 * 
 * 【模块概述】
 * 为记录预处理阶段中的宏提供操作接口
 * 
 * 【使用说明】
 * 1. 初始化后，才能操作
 * 
 * 【注意事项】
 * 1. 获取宏的值时，需要对返回值进行判断
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __MACRO_H__
#define __MACRO_H__

#include "DropLang.h"
#include "gm_hashtable.h"

#define MACRO_TAG           "macro"

// 定义宏表节点
typedef struct macro_node_t
{
    gm_char_t *value;           // 宏要替换的值
    gm_size_t value_len;        // 宏值的长度
    gm_size_t line;             // 宏所在的行数
} macro_node_t;


// 定义宏表
typedef struct macro
{
    gm_hashtable_t *ht;         // 哈希表存储
    gm_size_t count;            // 宏的数量
} macro_t;


GM_PUBLIC gm_bool_t macro_table_init(macro_t *macro);
GM_PUBLIC gm_bool_t macro_table_deinit(macro_t *macro);
GM_PUBLIC gm_bool_t add_macro(macro_t *macro, gm_char_t *key, macro_node_t *value);
GM_PUBLIC gm_bool_t remove_macro(macro_t *macro, gm_char_t *key);

GM_PUBLIC gm_bool_t check_macro_is_redefine(macro_t *macro, gm_char_t *key);
GM_PUBLIC gm_bool_t get_macro_value(macro_t *macro, gm_char_t *key, macro_node_t **value);


#endif /* __MACRO_H__ */
