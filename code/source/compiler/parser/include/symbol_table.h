/*************************************************************
 * 文件名称: symbol_table.h
 * 文件功能: 定义符号表的公共接口
 * 
 * 【模块概述】
 * 通过定义符号表接口给外部实现函数和变量的信息查询
 * 
 * 【使用说明】
 * 1. 初始化后，可以进行对应的操作
 * 
 * 【注意事项】
 * 1. struct和typedef等未实现
 * 2. 符号表的建立在语法分析阶段开始，语义分析阶段完善
 * 3. 符号的类型大小未完善，指针的大小需要根据系统位数决定
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#ifndef __SYMBOL_TABLE_H__
#define __SYMBOL_TABLE_H__

#include "DropLang.h"
#include "gm_list.h"
#include "gm_region.h"

#define SYMBOL_TAG      "symbol"


// 符号种类
typedef enum
{
    // 后期可扩展自定义类型，typedef，struct这种
    SYMBOL_SCOPE,                   // 作用域
    SYMBOL_FUNC,                    // 函数
    SYMBOL_TMP_VAR,                 // 临时未确定的变量
    SYMBOL_GLOBAL_VAR,              // 全局变量
    SYMBOL_FUNC_ARG_VAR,            // 函数形参
    SYMBOL_FUNC_LOCAL_VAR           // 函数局部变量

} SYMBOL_TYPE_E;

// 符号表条目
typedef struct symbol_entry
{
    gm_char_t *name;            // 符号原名，变量名，函数名这些
    gm_size_t size;             // 符号类型的大小
    SYMBOL_TYPE_E symbol_type;  // 符号种类
    gm_void_t *data;            // 一般是指向AST节点

    gm_list_t list;
} symbol_entry;

// 定义作用域
typedef struct scope
{
    gm_bool_t is_valid;         // 是否生效
    gm_int32_t level;           // 作用域层级，0最高，越大越小
    gm_size_t count;            // 符号数量
    gm_char_t *scope_name;      // 作用域名称
    symbol_entry *symbol;       // 符号列表
    struct scope *parent;       // 上一级作用域
} scope;

// 定义符号表
typedef struct symbol_table
{
    scope *current;         // 当前的作用域
    scope *global;          // 全局作用域
    gm_region_t *pool;      // 分配内存池
} symbol_table_t;


/*************************** 符号表相关 ************************/
GM_PUBLIC symbol_table_t* symbol_table_init(gm_char_t *name, gm_size_t size);
GM_PUBLIC gm_bool_t symbol_table_destroy(symbol_table_t *t);

GM_PUBLIC scope* create_local_scope(scope *parent);
GM_PUBLIC scope* create_global_scope(gm_void_t);
GM_PUBLIC gm_bool_t exit_current_scope(scope *s);
GM_PUBLIC scope* enter_new_scope(scope *parent, gm_char_t *name);

GM_PUBLIC gm_bool_t check_is_redefinition(scope *s, gm_char_t *name);

GM_PUBLIC gm_bool_t scope_add_symbol_entry(scope *s, symbol_entry *entry);
GM_PUBLIC symbol_entry* scope_create_symbol_entry(scope* scope,
    gm_char_t *name, SYMBOL_TYPE_E type, gm_void_t *data, gm_size_t size);
GM_PUBLIC gm_bool_t symbol_table_collect_symbol(symbol_table_t *t,
    gm_char_t *name, SYMBOL_TYPE_E type, gm_void_t *data, gm_size_t size);


GM_PUBLIC symbol_entry* scope_alloc_symbol_entry(scope* scope);
GM_PUBLIC symbol_entry* scope_find_symbol(scope *s, gm_char_t *name);
GM_PUBLIC symbol_entry* current_scope_find_symbol(scope* s, gm_char_t *name);
GM_PUBLIC gm_size_t scope_get_symbol_size(symbol_entry *entry);


#endif /* __SYMBOL_TABLE_H__ */
