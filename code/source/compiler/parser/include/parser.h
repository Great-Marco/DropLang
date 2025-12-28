/*************************************************************
 * 文件名称: parser.h
 * 文件功能: 定义语法分析的公共接口
 * 
 * 【模块概述】
 * 通过处理词法分析的token，完成语法分析，构建出抽象语法树
 * 
 * 【使用说明】
 * 1. 使用parser_create() 初始化
 * 2. 使用parser_analysis() 开始语法分析
 * 3. 使用parser_destroy() 销毁
 * 
 * 【注意事项】
 * 1. 目前只支持函数定义，局部变量定义，简单的加减法操作
 * 2. 其他语法规则未实现，如if语句识别
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __PARSER_H__
#define __PARSER_H__


#include "DropLang.h"
#include "gm_string.h"
#include "ast_builder.h"
#include "type_about.h"

#define PARSER_TAG       "parser"

typedef enum
{
    STMT_VAR_DECL,      // 变量声明
    STMT_TYPE_DEF,      // 类类型定义 (struct/union/enum)
    STMT_FUNC_DECL_DEF,
    STMT_FUNC_DECL,     // 函数声明
    STMT_FUNC_DEF,      // 函数定义
    STMT_TYPEDEF,       // typedef语句
    STMT_EOF,           // 文件结束语句

    STMT_UNKNOWN        // 未知类型（错误处理）
} GlobalStmtType;


typedef struct parser
{
    gm_char_t *file_name;   // 输入的文件名
    ast_t *tree;            // 抽象语法树
    symbol_table_t *table;  // 符号表
    gm_size_t stmt_num;     // 全局节点
} parser_t;


GM_PUBLIC parser_t* parser_create(gm_char_t *file_name);
GM_PUBLIC gm_bool_t parser_analysis(parser_t *parser);
GM_PUBLIC gm_bool_t parser_destroy(parser_t *parser);

#endif /* __PARSER_H__ */
