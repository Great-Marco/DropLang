#ifndef __SEMANTIC_H__
#define __SEMANTIC_H__



#include "ast_visitor.h"

#define SMTC_TAG        "semantic"
#define GLOBAL_SCOPE_NAME   "global scope"



typedef struct semantic_context
{
    astnode *root;              // 抽象语法树根节点
    symbol_table_t *table;      // 符号表
    ast_visitor_t *visitor;     // 语义分析的访问者
    ast_type_node *current_return_type; // 专用于函数返回值类型判断
    gm_size_t error_count;
} semantic_context_t;




GM_PUBLIC semantic_context_t* semantic_create(astnode *root, symbol_table_t *table);
GM_PUBLIC gm_bool_t semantic_analysis(semantic_context_t *context);
GM_PUBLIC gm_bool_t semantic_destroy(semantic_context_t *context);



#endif /* __SEMANTIC_H__ */