/**********************************************************
 * 文件名称: semantic.c
 * 文件功能: 语义分析的具体实现
 * 
 * 【实现概述】
 * 1. 采用访问者模式遍历抽象语法树，完成语义检查
 * 
 * 【核心算法】
 * 1. 访问者模式
 * 
 * 【性能考虑】
 * 1. 无
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/



#include "semantic.h"
#include "type_about.h"

GM_LOCAL gm_bool_t semantic_visit_container(ast_container_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_type(ast_type_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_indentifier(ast_identifier_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_var_decl(ast_var_decl_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_func_decl(ast_func_decl_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_var_ref(ast_var_ref_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_func_call(ast_func_call_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t semantic_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context);


// 定义语义分析的访问者
GM_LOCAL ast_visitor_t g_semantic_visitor =
{
    .visit_container = semantic_visit_container,
    .visit_type = semantic_visit_type,
    .visit_indentifier = semantic_visit_indentifier,
    .visit_var_decl = semantic_visit_var_decl,
    .visit_func_decl = semantic_visit_func_decl,
    .visit_return_stmt = semantic_visit_return_stmt,
    .visit_if_stmt = semantic_visit_if_stmt,
    .visit_unary_expr = semantic_visit_unary_expr,
    .visit_binary_expr = semantic_visit_binary_expr,
    .visit_var_ref = semantic_visit_var_ref,
    .visit_func_call = semantic_visit_func_call,
    .visit_literal_expr = semantic_visit_literal_expr,
};

// 语义分析的访问者入口
GM_LOCAL gm_bool_t semantic_visit(astnode *node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return astnode_visit(node, &g_semantic_visitor, context);
}

// 检查容器节点
GM_LOCAL gm_bool_t semantic_visit_container(ast_container_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    switch (node->type)
    {
        case ASTNODE_PROGRAM:
            GM_DEBUG(SMTC_TAG, "visit ASTNODE_PROGRAM\n");
            break;
        case ASTNODE_PARAM_LIST:
            GM_DEBUG(SMTC_TAG, "visit ASTNODE_PARAM_LIST\n");
            break;
        case ASTNODE_BLOCK_STMT:
            GM_DEBUG(SMTC_TAG, "visit ASTNODE_BLOCK_STMT\n");
            break;
        default:
            GM_DEBUG(SMTC_TAG, "visit error type\n");
            break;
    }

    gm_list_t *pos = GM_NULL;
    astnode *entry = GM_NULL;
    gm_bool_t is_success = GM_TRUE;

    // 遍历子节点
    gm_list_for_each(pos, &node->children)
    {
        entry = gm_list_entry(pos, astnode, list);
        if(entry)
        {
            is_success = semantic_visit(entry, context);
            if(!is_success)
            {
                GM_DEBUG(SMTC_TAG, "semantic_visit error\n");
                break;
            }
        }
    }

    return is_success;
}

// 检查类型节点
GM_LOCAL gm_bool_t semantic_visit_type(ast_type_node* node, gm_void_t *context)
{
    // GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    // GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 检查标识符节点
GM_LOCAL gm_bool_t semantic_visit_indentifier(ast_identifier_node* node, gm_void_t *context)
{
    // GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    // GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 检查变量定义语句
GM_LOCAL gm_bool_t semantic_visit_var_decl(ast_var_decl_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    // 检查初始化表达式和变量类型是否兼容
    if(node->init_value)
    {
        semantic_context_t *ctx = (semantic_context_t*)context;
        ast_type_node *expr_type = get_ast_expr_type(node->init_value);
        if(!expr_type)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of return expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }

        if(!is_type_compatible(node->var_type, expr_type, GM_TRUE))
        {
            // 打印两者类型
            GM_DEBUG(SMTC_TAG, "Error: is imcompatible\n");
            ctx->error_count++;
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}

// 检查函数定义语句
GM_LOCAL gm_bool_t semantic_visit_func_decl(ast_func_decl_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);


    // 进入函数的作用域
    semantic_context_t *ctx = (semantic_context_t*)context;
    scope *current_scope = ctx->table->current;
    ctx->table->current = node->func_scope;

    // 检查参数列表
    gm_bool_t is_success = semantic_visit(node->params, context);
    if (!is_success)
    {
        GM_DEBUG(SMTC_TAG, "function params semantic fail\n");
        return GM_FALSE;
    }

    // 设置返回值类型
    ast_type_node *old_return_type = ctx->current_return_type;
    ctx->current_return_type = node->return_type;

    // 检查函数体
    if(node->body)
    {
        is_success = semantic_visit(node->body, context);
        if (!is_success)
        {
            GM_DEBUG(SMTC_TAG, "function body semantic fail\n");
            return GM_FALSE;
        }
    }

    // 退出函数作用域，恢复返回值类型
    ctx->table->current = current_scope;
    ctx->current_return_type = old_return_type;

    return GM_TRUE;
}

// 检查 return 语句
GM_LOCAL gm_bool_t semantic_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    semantic_context_t *ctx = (semantic_context_t*)context;

    // 1、检查 return 语句是否在函数内部
    if(!ctx->current_return_type)
    {
        GM_DEBUG(SMTC_TAG, "Error: Return statement outside of function\n");
        ctx->error_count++;
        return GM_FALSE;
    }

    if(node->expr)
    {
        // 先遍历子节点
        gm_bool_t is_success = GM_FALSE;
        is_success = semantic_visit(node->expr, context);
        if(!is_success)
        {
            GM_DEBUG(SMTC_TAG, "semantic_visit fail\n");
            return GM_FALSE;
        }

        // 获取表达式类型
        ast_type_node *type = get_ast_expr_type(node->expr);
        if(GM_NULL == type)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of return expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }

        // 检查类型是否兼容
        is_success = is_type_compatible(ctx->current_return_type, type, GM_TRUE);
        if(!is_success)
        {
            // 打印两者类型
            GM_DEBUG(SMTC_TAG, "Error: return type is imcompatible\n");
            ctx->error_count++;
            return GM_FALSE;
        }
    }
    else
    {
        // 没有表达式的return语句（如"return;"）
        // 检查函数返回类型是否为void
        if (ctx->current_return_type->kind != TYPE_BASIC ||
            ctx->current_return_type->data.basic_type != BASIC_VOID)
        {
            GM_DEBUG(SMTC_TAG, "Error: Void function returning a value\n");
            ctx->error_count++;
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}

// 检查 if 语句，未实现
GM_LOCAL gm_bool_t semantic_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    return GM_TRUE;
}

// 检查一元表达式，未实现
GM_LOCAL gm_bool_t semantic_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 检查二元表达式，简单实现
GM_LOCAL gm_bool_t semantic_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    // 检查表达式的类型是否已经推导过
    if(node->expr_type)
    {
        return GM_TRUE;
    }
    
    ast_type_node *left_type = get_ast_expr_type(node->left);
    ast_type_node *right_type = get_ast_expr_type(node->right);

    gm_bool_t is_success = GM_FALSE;
    semantic_context_t *ctx = (semantic_context_t*)context;
    // 未推导的类型通常是变量引用，函数调用等
    if(!left_type)
    {
        // 语义分析过程推导
        is_success = semantic_visit(node->left, context);
        if(!is_success)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of left expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }
        // 重新获取表达式类型
        left_type = get_ast_expr_type(node->left);
    }

    if(!right_type)
    {
        // 语义分析过程推导
        is_success = semantic_visit(node->right, context);
        if(!is_success)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of right expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }
        // 重新获取表达式类型
        right_type = get_ast_expr_type(node->right);
    }

    ast_type_node *expr_type = infer_binary_expr_node(node);
    if(!expr_type)
    {
        GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of binary expression\n");
        ctx->error_count++;
        return GM_FALSE;
    }
    node->expr_type = expr_type;

    return GM_TRUE;
}

// 检查变量引用表达式
GM_LOCAL gm_bool_t semantic_visit_var_ref(ast_var_ref_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    semantic_context_t *ctx = (semantic_context_t*)context;

    // 检查变量是否存在
    symbol_entry *entry = scope_find_symbol(ctx->table->current, node->var->name);
    if(!entry)
    {
        GM_DEBUG(SMTC_TAG, "Error: Use of undeclared identifier '%s'\n",
            node->var->name);
        ctx->error_count++;
        return GM_FALSE;
    }

    // 设置变量引用类型，从符号表获取
    ast_var_decl_node * var = (ast_var_decl_node*)entry->data;
    node->expr_type = var->var_type;

    return GM_TRUE;
}

// 检查函数调用
GM_LOCAL gm_bool_t semantic_visit_func_call(ast_func_call_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    semantic_context_t *ctx = (semantic_context_t*)context;
    gm_char_t *name = node->func->data.indentifier->name;

    // 检查函数是否存在
    symbol_entry * entry = scope_find_symbol(ctx->table->current, name);
    if(!entry)
    {
        GM_DEBUG(SMTC_TAG, "Error: Use of undeclared identifier '%s'\n", name);
        ctx->error_count++;
        return GM_FALSE;
    }

    // 检查函数参数是否匹配，可以直接比较地址值，因为符号表直接存储
    ast_func_decl_node *func = (ast_func_decl_node*)entry->data;
    if(node->args != func->params->data.container)
    {
        return GM_FALSE;
    }

    // 设置函数返回值类型，从符号表获取
    node->expr_type = func->return_type;

    return GM_TRUE;
}

// 检查常量表达式，未完善
GM_LOCAL gm_bool_t semantic_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 语义分析遍历开始点
GM_LOCAL gm_bool_t semantic_visit_start(semantic_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return semantic_visit(context->root, (gm_void_t*)context);
}

// 语义分析上下文初始化
GM_PUBLIC semantic_context_t* semantic_create(astnode *root, symbol_table_t *table)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == root, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == table, GM_NULL);

    semantic_context_t *ctx = (semantic_context_t*)GM_MALLOC(sizeof(semantic_context_t));
    if(!ctx)
    {
        GM_DEBUG(SMTC_TAG, "context GM_MALLOC fail\n");
        return GM_NULL;
    }

    ctx->root = root;
    ctx->visitor = &g_semantic_visitor;
    ctx->table = table;
    ctx->current_return_type = GM_NULL;
    ctx->error_count = 0;

    return ctx;
}

// 语义分析上下文销毁
GM_PUBLIC gm_bool_t semantic_destroy(semantic_context_t *context)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    GM_MEMSET((gm_void_t*)context, 0, sizeof(semantic_context_t));
    GM_FREE(context);

    return GM_TRUE;
}

// 语义分析主流程
GM_PUBLIC gm_bool_t semantic_analysis(semantic_context_t *context)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    GM_DEBUG(SMTC_TAG, "start\n");

    gm_bool_t is_success = semantic_visit_start(context);
    if(!is_success)
    {
        GM_DEBUG(SMTC_TAG, "semantic error count is %d\n", context->error_count);
    }
    else
    {
        GM_DEBUG(SMTC_TAG, "source semantic success!\n\n");
    }

    GM_DEBUG(SMTC_TAG, "finish\n");

    return is_success;
}
