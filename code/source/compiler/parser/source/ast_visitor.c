/**********************************************************
 * 文件名称: ast_visitor.c
 * 文件功能: 抽象语法树的访问者模式的具体实现
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 略
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#include "ast_visitor.h"

// 统一的 astnode 访问接口
GM_PUBLIC gm_bool_t astnode_visit(astnode* node,
    ast_visitor_t* visitor, gm_void_t* context)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == visitor, GM_FALSE);

    gm_bool_t is_success = GM_FALSE;
    switch (node->type)
    {
        case ASTNODE_PROGRAM:
        case ASTNODE_PARAM_LIST:
        case ASTNODE_BLOCK_STMT:
            if(visitor->visit_container)
            {
                is_success = visitor->visit_container(node->data.container, context);
            }
            break;

        case ASTNODE_TYPE:
            if(visitor->visit_type)
            {
                is_success = visitor->visit_type(node->data.type_node, context);
            }
            break;
        case ASTNODE_IDENTIFIER:
            if(visitor->visit_indentifier)
            {
                is_success = visitor->visit_indentifier(node->data.indentifier, context);
            }
            break;

        case ASTNODE_VARIABLE_DECL:
            if(visitor->visit_var_decl)
            {
                is_success = visitor->visit_var_decl(node->data.var_decl, context);
            }
            break;
        case ASTNODE_FUNCTION_DECL:
            if(visitor->visit_func_decl)
            {
                is_success = visitor->visit_func_decl(node->data.func_decl, context);
            }
            break;

        case ASTNODE_RETURN_STMT:
            if(visitor->visit_return_stmt)
            {
                is_success = visitor->visit_return_stmt(node->data.return_stmt, context);
            }
            break;
        case ASTNODE_IF_STMT:
            if(visitor->visit_if_stmt)
            {
                is_success = visitor->visit_if_stmt(node->data.if_stmt, context);
            }
            break;

        case ASTNODE_UNARY_EXPR:
            if(visitor->visit_unary_expr)
            {
                is_success = visitor->visit_unary_expr(node->data.unary_expr, context);
            }
            break;
        case ASTNODE_BINARY_EXPR:
            if(visitor->visit_binary_expr)
            {
                is_success = visitor->visit_binary_expr(node->data.binary_expr, context);
            }
            break;

        case ASTNODE_VAR_REF:
            if(visitor->visit_var_ref)
            {
                is_success = visitor->visit_var_ref(node->data.var_ref, context);
            }
            break;
        case ASTNODE_FUNCTION_CALL:
            if(visitor->visit_func_call)
            {
                is_success = visitor->visit_func_call(node->data.func_call, context);
            }
            break;

        case ASTNODE_LITERAL_EXPR:
            if(visitor->visit_literal_expr)
            {
                is_success = visitor->visit_literal_expr(node->data.literal_expr, context);
            }
            break;

        default:
            break;
    }

    return is_success;
}