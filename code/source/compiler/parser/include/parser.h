#ifndef __PARSER_H__
#define __PARSER_H__


#include "DropLang.h"
#include "gm_region.h"

#define PARSER_TAG       "parser"


typedef enum
{
    STMT_VAR_DECL,      // 变量声明
    STMT_TYPE_DEF,      // 类类型定义 (struct/union/enum)
    STMT_FUNC_DECL,     // 函数声明
    STMT_FUNC_DEF,      // 函数定义
    STMT_TYPEDEF,       // typedef语句
    STMT_EOF,           // 文件结束语句

    STMT_UNKNOWN        // 未知类型（错误处理）
} GlobalStmtType;

typedef struct astnode
{
    struct astnode *parent;
    struct astnode *child;
    gm_size_t child_num;
} ASTNode;



typedef struct parser
{
    gm_region_t *node_pool;
    gm_size_t size;
} Parser;




int parser(void);

int ast_builder(void);





#endif /* __PARSER_H__ */