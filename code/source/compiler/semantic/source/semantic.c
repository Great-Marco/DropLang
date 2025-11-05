

#include "semantic.h"
#include "gm_string.h"

semantic_context_t* g_semantic_context = GM_NULL;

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


// 定义语义分析的访问者
ast_visitor_t g_semantic_visitor =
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

gm_bool_t semantic_visit(astnode *node, gm_void_t *context)
{
    return astnode_visit(node, &g_semantic_visitor, context);
}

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

    gm_list_for_each(pos, &node->children)
    {
        entry = gm_list_entry(pos, astnode, list);
        if(entry)
        {
            status = semantic_visit(entry, context);
            if(GM_FALSE == status)
            {
                GM_DEBUG(SMTC_TAG, "");
                break;
            }
        }
    }

    return status;
}

gm_bool_t semantic_visit_type(ast_type_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t semantic_visit_indentifier(ast_identifier_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    // 是否有

    return GM_TRUE;
}

gm_bool_t semantic_visit_var_decl(ast_var_decl_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    symbol_entry *entry = GM_NULL;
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

    }

    return GM_TRUE;
}

gm_bool_t semantic_visit_func_decl(ast_func_decl_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    symbol_entry *entry = GM_NULL;
    semantic_context_t *ctx = (semantic_context_t*)context;

    scope *current = ctx->table->current;
    scope *new = GM_NULL;
    gm_char_t *name = node->func_name->name;

    // 检查是否重定义
    status = check_redefinition(current, name);
    if(status)
    {
        GM_DEBUG(SMTC_TAG, "function \"%s\" redefinition\n", name);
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

    // 函数名加入符号表
    scope_add_symbol(current, entry);

    // 进入新的作用域
    new = enter_new_scope(current, name);
    ctx->table->current = new;

    // 检查参数列表
    semantic_visit(node->params, context);

    // 检查函数体
    if(node->body)
    {
        // 需要检查return语句类型与函数返回值类型是否兼容
        semantic_visit(node->body, context);
    }

    return GM_TRUE;
}

gm_bool_t semantic_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);


    // 获取表达式类型

    // 检查类型是否兼容

    return GM_TRUE;
}

gm_bool_t semantic_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);
}

gm_bool_t semantic_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t semantic_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    return GM_TRUE;
}

gm_bool_t semantic_visit_var_ref(ast_var_ref_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t semantic_visit_func_call(ast_func_call_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t semantic_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node , GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}



// 遍历开始点
gm_bool_t semantic_visit_start(semantic_context_t *context)
{
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return semantic_visit(context->root, (gm_void_t*)context);
}


GM_PUBLIC semantic_context_t* semantic_init(astnode *root)
{
    GM_PARAM_CHECK(GM_NULL == root, GM_NULL);

    semantic_context_t* ctx = GM_NULL;

    ctx = (semantic_context_t*)GM_MALLOC(sizeof(semantic_context_t));
    if(GM_NULL == ctx)
    {
        GM_DEBUG(SMTC_TAG, "ctx GM_MALLOC fail\n");
        return GM_NULL;
    }

    ctx->root = root;
    ctx->visitor = &g_semantic_visitor;
    ctx->table = symbol_table_init();

    return ctx;
}

GM_PUBLIC gm_bool_t semantic_destroy(semantic_context_t *context)
{
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    GM_FREE(context);
    g_semantic_context = GM_NULL;

    return GM_TRUE;
}



// 语义分析
GM_PUBLIC gm_bool_t semantic_analysis(semantic_context_t *semantic)
{
    GM_PARAM_CHECK(GM_NULL == semantic, GM_FALSE);

    GM_DEBUG(SMTC_TAG, "start\n");
    gm_bool_t status = GM_FALSE;

    g_semantic_context = semantic;

    status = semantic_visit_start(g_semantic_context);
    if(GM_FALSE == status)
    {
        GM_DEBUG(SMTC_TAG, "semantic_visit_start error\n");
    }

    GM_DEBUG(SMTC_TAG, "finish\n");

    return GM_TRUE;
}
