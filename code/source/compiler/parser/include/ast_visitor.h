#ifndef __AST_VISITOR_H__
#define __AST_VISITOR_H__

#include "ast_builder.h"

// 访问者
typedef struct ast_visitor
{
    // 容器节点
    gm_bool_t (*visit_container) (ast_container_node* node, gm_void_t *context);

    // 基础节点
    gm_bool_t (*visit_type) (ast_type_node* node, gm_void_t *context);
    gm_bool_t (*visit_indentifier) (ast_identifier_node* node, gm_void_t *context);

    // 声明节点
    gm_bool_t (*visit_var_decl) (ast_var_decl_node* node, gm_void_t *context);
    gm_bool_t (*visit_func_decl) (ast_func_decl_node* node, gm_void_t *context);

    // 语句节点
    gm_bool_t (*visit_return_stmt) (ast_return_stmt_node* node, gm_void_t *context);
    gm_bool_t (*visit_if_stmt) (ast_if_stmt_node* node, gm_void_t *context);

    // 表达式节点
    gm_bool_t (*visit_unary_expr) (ast_unary_expr_node* node, gm_void_t *context);
    gm_bool_t (*visit_binary_expr) (ast_binary_expr_node* node, gm_void_t *context);
    gm_bool_t (*visit_var_ref) (ast_var_ref_node* node, gm_void_t *context);
    gm_bool_t (*visit_func_call) (ast_func_call_node* node, gm_void_t *context);
    gm_bool_t (*visit_literal_expr) (ast_literal_expr_node* node, gm_void_t *context);

} ast_visitor_t;

GM_PUBLIC gm_bool_t astnode_visit(astnode* node,
    ast_visitor_t* visitor, gm_void_t* context);


#endif /* __AST_VISITOR_H__ */
