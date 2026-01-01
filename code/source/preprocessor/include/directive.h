/*************************************************************
 * 文件名称: directive.h
 * 文件功能: 定义预处理指令集的公共接口
 * 
 * 【模块概述】
 * 通过行处理器来处理源程序中的每个逻辑行，解析预处理指令
 * 
 * 【使用说明】
 * 1. line_handler_run() 只处理一个逻辑行
 * 
 * 【注意事项】
 * 1. 部分预处理指令留有扩展，未完成实现，如include
 * 2. 宏展开，目前只支持一级展开
 * 3. 条件编译的表达式只支持简单的整型和宏
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/


#ifndef __DIRECTIVE_H__
#define __DIRECTIVE_H__

#include "DropLang.h"
#include "gm_file.h"
#include "gm_region.h"
#include "macro.h"
#include "logic_line.h"

#define DIR_TAG         "directive"

// 预处理指令类型
typedef enum
{
    DIR_NONE = -1,
    // 宏定义
    DIR_DEFINE = 0,
    DIR_UNDEF,

    // 条件编译
    DIR_IF,
    DIR_ELIF,
    DIR_ELSE,
    DIR_IFDEF,
    DIR_IFNDEF,
    DIR_ENDIF,

    // include
    DIR_INCLUDE,
    DIR_MAX
} DIR_TYPE_E;



// 条件编译指令类型
typedef enum
{
    COND_IF,
    COND_ELIF,
    COND_ELSE,
    COND_IFDEF,
    COND_IFNDEF,
    COND_ENDIF,
} COND_COMPILE_E;


// 定义条件编译节点
typedef struct cond_compile_node_t
{
    COND_COMPILE_E type;
    gm_size_t line;                 // 条件编译指令所在行数
    gm_bool_t is_active;            // 节点是否活跃
    gm_bool_t seen_true;            // 是否已经遇到真分支
    gm_bool_t in_else_branch;       // 是否在else分支
    struct cond_compile_node_t *prev;
} cond_compile_node_t;

// 定义条件编译栈
typedef struct cond_compile
{
    cond_compile_node_t *top;
    gm_size_t depth;
} cond_compile_t;

// 定义行处理器
typedef struct line_handler
{
    gm_region_t *pool;          // 内存池
    macro_t macro_table;        // 宏表
    cond_compile_t cc;          // 条件编译栈
} line_handler_t;

// 条件编译指令函数指针
typedef (*handle_func_t)(line_handler_t* handler, logic_line_t* line);

// 定义条件编译指令结构体
typedef struct dir_keyword
{
    DIR_TYPE_E type;
    gm_char_t* keyword;
    handle_func_t func;
} dir_keyword_t;


GM_PUBLIC line_handler_t* line_handler_create(gm_size_t pool_size);
GM_PUBLIC gm_bool_t line_handler_destroy(line_handler_t* handler);
GM_PUBLIC gm_bool_t line_handler_run(line_handler_t *handler,
    logic_line_t *line, gm_file_buffer_t *fb_write);


#endif /* __DIRECTIVE_H__ */
