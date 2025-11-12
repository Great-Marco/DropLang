

#include "semantic.h"
#include "gm_string.h"

gm_bool_t semantic_visit_container(ast_container_node* node, gm_void_t *context);
gm_bool_t semantic_visit_type(ast_type_node* node, gm_void_t *context);
gm_bool_t semantic_visit_indentifier(ast_identifier_node* node, gm_void_t *context);
gm_bool_t semantic_visit_var_decl(ast_var_decl_node* node, gm_void_t *context);
gm_bool_t semantic_visit_func_decl(ast_func_decl_node* node, gm_void_t *context);
gm_bool_t semantic_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context);
gm_bool_t semantic_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context);
gm_bool_t semantic_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context);
gm_bool_t semantic_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context);
gm_bool_t semantic_visit_var_ref(ast_var_ref_node* node, gm_void_t *context);
gm_bool_t semantic_visit_func_call(ast_func_call_node* node, gm_void_t *context);
gm_bool_t semantic_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context);

// 语义分析上下文
GM_LOCAL semantic_context_t* g_semantic_context = GM_NULL;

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
gm_bool_t semantic_visit(astnode *node, gm_void_t *context)
{
    return astnode_visit(node, &g_semantic_visitor, context);
}

// 检查容器节点
gm_bool_t semantic_visit_container(ast_container_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_list_t *pos = GM_NULL;
    astnode *entry = GM_NULL;
    gm_bool_t status = GM_FALSE;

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

    // 遍历子节点
    gm_list_for_each(pos, &node->children)
    {
        entry = gm_list_entry(pos, astnode, list);
        if(entry)
        {
            status = semantic_visit(entry, context);
            if(GM_FALSE == status)
            {
                GM_DEBUG(SMTC_TAG, "semantic_visit error\n");
                break;
            }
        }
    }

    return status;
}

gm_bool_t semantic_visit_type(ast_type_node* node, gm_void_t *context)
{
    // GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    // GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t semantic_visit_indentifier(ast_identifier_node* node, gm_void_t *context)
{
    // GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    // GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 检查变量定义语句
gm_bool_t semantic_visit_var_decl(ast_var_decl_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    symbol_entry *entry = GM_NULL;
    ast_type_node *expr_type = GM_NULL;
    semantic_context_t *ctx = (semantic_context_t*)context;

    scope *current = ctx->table->current;
    gm_char_t *name = node->var_name->name;

    // 检查是否重定义
    status = check_redefinition(current, name);
    if(status)
    {
        GM_DEBUG(SMTC_TAG, "var \"%s\" redefinition\n", name);
        return GM_FALSE;
    }

    entry = scope_alloc_symbol_entry(current);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SMTC_TAG, "scope_alloc_symbol_entry fail\n");
        return GM_FALSE;
    }

    entry->name = name;
    entry->is_func = GM_FALSE;
    entry->data.var = node;

    // 变量加入符号表
    scope_add_symbol(current, entry);

    // 检查初始化表达式和变量类型是否兼容
    if(node->init_value)
    {
        expr_type = get_ast_expr_type(node->init_value);
        if(GM_NULL == expr_type)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of return expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }

        status = is_type_compatible(node->var_type , expr_type, GM_TRUE);
        if(GM_FALSE == status)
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
gm_bool_t semantic_visit_func_decl(ast_func_decl_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    symbol_entry *entry = GM_NULL;
    semantic_context_t *ctx = (semantic_context_t*)context;

    scope *new_scope = GM_NULL;
    scope *current_scope = ctx->table->current;
    gm_char_t *name = node->func_name->name;
    ast_type_node *old_return_type = GM_NULL;

    // 检查是否重定义
    status = check_redefinition(current_scope, name);
    if(status)
    {
        GM_DEBUG(SMTC_TAG, "function \"%s\" redefinition\n", name);
        return GM_FALSE;
    }

    entry = scope_alloc_symbol_entry(current_scope);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SMTC_TAG, "scope_alloc_symbol_entry fail\n");
        return GM_FALSE;
    }

    entry->name = name;
    entry->is_func = GM_TRUE;
    entry->data.func = node;

    // 函数名加入符号表
    scope_add_symbol(current_scope, entry);

    // 进入新的作用域
    new_scope = enter_new_scope(current_scope, name);
    ctx->table->current = new_scope;

    // 检查参数列表
    status = semantic_visit(node->params, context);
    if (GM_FALSE == status)
    {
        GM_DEBUG(SMTC_TAG, "function params semantic fail\n");
        return GM_FALSE;
    }

    // 设置返回值类型
    old_return_type = ctx->current_return_type;
    ctx->current_return_type = node->return_type;

    // 检查函数体
    if(node->body)
    {
        status = semantic_visit(node->body, context);
        if (GM_FALSE == status)
        {
            GM_DEBUG(SMTC_TAG, "function body semantic fail\n");
            return GM_FALSE;
        }
    }

    // 退出作用域，恢复返回值类型
    exit_current_scope(new_scope);
    ctx->current_return_type = old_return_type;

    return GM_TRUE;
}

// 检查 return 语句
gm_bool_t semantic_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    semantic_context_t *ctx = (semantic_context_t*)context;
    ast_type_node *type = GM_NULL;
    gm_bool_t status = GM_FALSE;

    // 1、检查 return 语句是否在函数内部
    if(GM_NULL == ctx->current_return_type)
    {
        GM_DEBUG(SMTC_TAG, "Error: Return statement outside of function\n");
        ctx->error_count++;
        return GM_FALSE;
    }

    if(node->expr)
    {
        // 先遍历子节点
        semantic_visit(node->expr, context);

        // 获取表达式类型
        type = get_ast_expr_type(node->expr);
        if(GM_NULL == type)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of return expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }

        // 检查类型是否兼容
        status = is_type_compatible(ctx->current_return_type, type, GM_TRUE);
        if(GM_FALSE == status)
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

// 检查 if 语句
gm_bool_t semantic_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    return GM_TRUE;
}

// 检查一元表达式
gm_bool_t semantic_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 检查二元表达式
gm_bool_t semantic_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    ast_type_node *expr_type = GM_NULL;
    ast_type_node *left_type = GM_NULL;
    ast_type_node *right_type = GM_NULL;
    semantic_context_t *ctx = (semantic_context_t*)context;

    // 检查表达式的类型是否已经推导过
    if(node->expr_type)
    {
        return GM_TRUE;
    }

    left_type = get_ast_expr_type(node->left);
    right_type = get_ast_expr_type(node->right);

    // 未推导的类型通常是变量引用，函数调用等
    if(GM_NULL == left_type)
    {
        // 语义分析过程推导
        status = semantic_visit(node->left, context);
        if(GM_FALSE == status)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of left expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }
        // 重新获取表达式类型
        left_type = get_ast_expr_type(node->left);
    }

    if(GM_NULL == right_type)
    {
        // 语义分析过程推导
        status = semantic_visit(node->right, context);
        if(GM_FALSE == status)
        {
            GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of right expression\n");
            ctx->error_count++;
            return GM_FALSE;
        }
        // 重新获取表达式类型
        right_type = get_ast_expr_type(node->right);
    }

    expr_type = infer_binary_expr_node(node);
    if(GM_NULL == expr_type)
    {
        GM_DEBUG(SMTC_TAG, "Error: Cannot determine type of binary expression\n");
        ctx->error_count++;
        return GM_FALSE;
    }
    node->expr_type = expr_type;

    return GM_TRUE;
}

// 检查变量引用表达式
gm_bool_t semantic_visit_var_ref(ast_var_ref_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    semantic_context_t *ctx = (semantic_context_t*)context;
    symbol_entry *entry = GM_NULL;

    // 检查变量是否存在
    entry = scope_find_symbol(ctx->table->current, node->var->name);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SMTC_TAG, "Error: Use of undeclared identifier '%s'\n", node->var->name);
        ctx->error_count++;
        return GM_FALSE;
    }

    // 设置变量引用类型，从符号表获取
    node->expr_type = entry->data.var->var_type;

    return GM_TRUE;
}

// 检查函数调用
gm_bool_t semantic_visit_func_call(ast_func_call_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    semantic_context_t *ctx = (semantic_context_t*)context;
    symbol_entry *entry = GM_NULL;
    gm_char_t *name = GM_NULL;

    name = node->func->data.indentifier->name;

    // 检查函数是否存在
    entry = scope_find_symbol(ctx->table->current, name);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SMTC_TAG, "Error: Use of undeclared identifier '%s'\n", name);
        ctx->error_count++;
        return GM_FALSE;
    }

    // 检查函数参数是否匹配，可以直接比较地址值，因为符号表直接存储
    if(node->args != entry->data.func->params->data.container)
    {
        return GM_FALSE;
    }

    // 设置函数返回值类型，从符号表获取
    node->expr_type = entry->data.func->return_type;

    return GM_TRUE;
}

// 检查常量表达式
gm_bool_t semantic_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}



// 语义分析遍历开始点
gm_bool_t semantic_visit_start(semantic_context_t *context)
{
    return semantic_visit(context->root, (gm_void_t*)context);
}

// 语义分析上下文初始化
GM_PUBLIC semantic_context_t* semantic_init(astnode *root)
{
    GM_PARAM_CHECK(GM_NULL == root, GM_NULL);

    if(g_semantic_context)
    {
        return g_semantic_context;
    }

    g_semantic_context = (semantic_context_t*)GM_MALLOC(sizeof(semantic_context_t));
    if(GM_NULL == g_semantic_context)
    {
        GM_DEBUG(SMTC_TAG, "g_semantic_context GM_MALLOC fail\n");
        return GM_NULL;
    }

    g_semantic_context->root = root;
    g_semantic_context->visitor = &g_semantic_visitor;
    g_semantic_context->table = symbol_table_init();
    g_semantic_context->current_return_type = GM_NULL;
    g_semantic_context->error_count = 0;

    return g_semantic_context;
}

// 语义分析上下文销毁
GM_PUBLIC gm_bool_t semantic_destroy(semantic_context_t *context)
{
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    GM_FREE(context);
    g_semantic_context = GM_NULL;

    return GM_TRUE;
}

// 语义分析主流程
GM_PUBLIC gm_bool_t semantic_analysis(gm_void_t)
{
    GM_PARAM_CHECK(GM_NULL == g_semantic_context, GM_FALSE);

    GM_DEBUG(SMTC_TAG, "start\n");
    gm_bool_t status = GM_FALSE;

    status = semantic_visit_start(g_semantic_context);
    if(GM_FALSE == status)
    {
        GM_DEBUG(SMTC_TAG, "semantic error count is %d\n", g_semantic_context->error_count);
    }
    else
    {
        GM_DEBUG(SMTC_TAG, "source semantic success!\n\n");
    }

    GM_DEBUG(SMTC_TAG, "finish\n");

    return GM_TRUE;
}
