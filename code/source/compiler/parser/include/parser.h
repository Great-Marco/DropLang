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
    gm_char_t *file_name;
    ast_t *tree;            // 抽象语法树
    symbol_table_t *table;  // 符号表
    gm_size_t size;
    gm_size_t stmt_num;
} parser_t;


GM_PUBLIC parser_t* parser_create(gm_char_t *file_name);
GM_PUBLIC gm_bool_t parser_analysis(parser_t *parser);
GM_PUBLIC gm_bool_t parser_destroy(parser_t *parser);

#endif /* __PARSER_H__ */
