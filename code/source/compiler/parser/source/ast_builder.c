

#include "parser.h"

GM_LOCAL ast_t* g_ast = GM_NULL;
GM_LOCAL type_pool_t* g_type_pool = GM_NULL;


// ast 节点分配专属内存池
GM_LOCAL gm_void_t* ast_node_alloc(gm_size_t size)
{
    return gm_region_alloc(g_ast->astnode_pool, size);
}

// ast 字符串分配专属内存池
GM_LOCAL gm_uint8_t* ast_string_alloc(gm_char_t *string, gm_int32_t length)
{
    return gm_string_table_strdup(g_ast->string_pool, string, length);
}


GM_LOCAL type_pool_t* type_pool_create(gm_void_t)
{
    type_pool_t *pool = GM_NULL;
    pool = (type_pool_t*)GM_MALLOC(sizeof(type_pool_t));
    if(GM_NULL == pool)
    {
        GM_DEBUG(AST_TAG, "pool GM_MALLOC fail\n");
        return GM_NULL;
    }

    pool->basic_int = create_basic_type_node(BASIC_INT, "int");
    pool->basic_char = create_basic_type_node(BASIC_CHAR, "char");
    pool->basic_void = create_basic_type_node(BASIC_VOID, "void");
    pool->basic_double = create_basic_type_node(BASIC_DOUBLE, "double");

    pool->int_p = create_pointer_type_node(pool->basic_int);
    pool->char_p = create_pointer_type_node(pool->basic_char);
    pool->void_p = create_pointer_type_node(pool->basic_void);
    pool->double_p = create_pointer_type_node(pool->basic_double);
    pool->string = pool->char_p;

    g_type_pool = pool;

    return pool;
}

GM_LOCAL gm_bool_t type_pool_destroy(type_pool_t *pool)
{
    GM_PARAM_CHECK(GM_NULL == pool, GM_FALSE);

    GM_MEMSET((gm_void_t*)pool, 0, sizeof(type_pool_t));
    GM_FREE(pool);
    pool = GM_NULL;

    return GM_TRUE;
}


GM_PUBLIC ast_type_node* create_basic_type_node_from_pool(BASIC_TYPE_E basic_type)
{
    ast_type_node *n = GM_NULL;
    type_pool_t *pool = g_type_pool;
    switch (basic_type)
    {
        case BASIC_INT:
            n = pool->basic_int;
            break;

        case BASIC_CHAR:
            n = pool->basic_char;
            break;

        case BASIC_VOID:
            n = pool->basic_void;
            break;

        case BASIC_DOUBLE:
            n = pool->basic_double;
            break;

        default:
            break;
    }

    return n;
}


// 创建基本的astnode
GM_PUBLIC astnode* create_astnode(ASTNODE_TYPE_E type)
{
    astnode *n = GM_NULL;
    n = (astnode*)ast_node_alloc(sizeof(astnode));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc fail\n");
        return GM_NULL;
    }

    n->type = type;
    gm_list_init(&n->list);

    return n;
}

// 创建带数据包装的astnode
GM_PUBLIC astnode* create_wrap_astnode(ASTNODE_TYPE_E type, gm_void_t *data)
{
    GM_PARAM_CHECK(GM_NULL == data, GM_NULL);

    astnode *n = GM_NULL;
    n = create_astnode(type);
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n create_astnode fail\n");
        return GM_NULL;
    }

    n->data.wrap = data;

    return n;
}


GM_PUBLIC astnode* create_container_node(ASTNODE_TYPE_E ast_type,
    CONTAINER_TYPE_E c_type)
{
    astnode *n = GM_NULL;
    n = create_astnode(ast_type);
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n create_astnode fail\n");
        return n;
    }

    ast_container_node *container = GM_NULL;
    container = (ast_container_node*)ast_node_alloc(sizeof(ast_container_node));
    if(GM_NULL == container)
    {
        GM_DEBUG(AST_TAG, "container ast_node_alloc fail\n");
        return n;
    }

    container->count = 0;
    container->type = ast_type;
    container->c_type = c_type;
    gm_list_init(&container->children);

    n->data.container = container;

    return n;
}


GM_PUBLIC gm_bool_t container_add_child(astnode* container, astnode* child)
{
    GM_PARAM_CHECK(GM_NULL == child, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == container, GM_FALSE);

    if(!((ASTNODE_PROGRAM == container->type) ||
        (ASTNODE_PARAM_LIST == container->type) ||
        (ASTNODE_BLOCK_STMT == container->type)))
    {
        return GM_FALSE;
    }

    ast_container_node *cont = container->data.container;

    gm_list_insert_tail(&cont->children, &child->list);
    cont->count++;

    return GM_TRUE;
}

GM_PUBLIC gm_int32_t container_get_child_count(astnode* container)
{
    GM_PARAM_CHECK(GM_NULL == container, -1);

    if(!(ASTNODE_PROGRAM == container->type) ||
        (ASTNODE_PARAM_LIST == container->type) ||
        (ASTNODE_BLOCK_STMT == container->type))
    {
        return -1;
    }

    return container->data.container->count;
}


GM_PUBLIC astnode* create_program_node(gm_void_t)
{
    return create_container_node(ASTNODE_PROGRAM, CONTAINER_PROGRAM);
}

GM_PUBLIC astnode* create_param_list_node(gm_void_t)
{
    return create_container_node(ASTNODE_PARAM_LIST, CONTAINER_PARAM_LIST);
}

GM_PUBLIC astnode* create_block_stmt_node(gm_void_t)
{
    return create_container_node(ASTNODE_BLOCK_STMT, CONTAINER_BLOCK_STMT);
}

GM_PUBLIC ast_type_node* create_basic_type_node(BASIC_TYPE_E basic_type,
    gm_char_t *type_name)
{
    GM_PARAM_CHECK(GM_NULL == type_name, GM_NULL);

    ast_type_node* n = GM_NULL;
    n = (ast_type_node*)ast_node_alloc(sizeof(ast_type_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc fail\n");
        return n;
    }

    n->type = ASTNODE_TYPE;
    n->kind = TYPE_BASIC;
    n->type_name = type_name;
    n->data.basic_type = basic_type;

    switch (basic_type)
    {
        case BASIC_CHAR:
            n->type_size = 1;
            break;
        case BASIC_INT:
            n->type_size = 4;
            break;
        case BASIC_DOUBLE:
            n->type_size = 8;
            break;
        default:
            n->type_size = 0;
            break;
    }

    return n;
}

GM_PUBLIC ast_type_node* create_pointer_type_node(ast_type_node* base_type)
{
    GM_PARAM_CHECK(GM_NULL == base_type, GM_NULL);

    ast_type_node *n = GM_NULL;
    gm_char_t *type_name = GM_NULL;
    gm_size_t type_name_len = 0;
    n = (ast_type_node*)ast_node_alloc(sizeof(ast_type_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc fail\n");
        return n;
    }

    type_name_len = strlen(base_type->type_name) + 1 + 1;
    type_name = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * type_name_len);
    if(GM_NULL == type_name)
    {
        GM_DEBUG(AST_TAG, "type_name GM_MALLOC fail\n");
        n->type_name = base_type->type_name;
    }
    else
    {
        GM_SPRINTF(type_name, "%s*", base_type->type_name);
        n->type_name = ast_string_alloc(type_name, type_name_len);
        GM_FREE(type_name);
    }

    n->type = ASTNODE_TYPE;
    n->kind = TYPE_POINTER;
    n->data.pointer.base_type = base_type;
    n->type_size = get_pointer_size(32);    // 需要根据系统架构决定

    return n;
}

GM_PUBLIC ast_type_node* create_array_type_node(ast_type_node* elem_type,
    gm_int32_t size)
{
    GM_PARAM_CHECK(GM_NULL == elem_type, GM_NULL);

    ast_type_node* n = GM_NULL;
    gm_char_t *type_name = GM_NULL;
    gm_size_t type_name_len = 0;
    n = (ast_type_node*)ast_node_alloc(sizeof(ast_type_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc fail\n");
        return n;
    }

    type_name_len = strlen(elem_type->type_name) + 1 + 1;
    type_name = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * type_name_len);
    if(GM_NULL == type_name)
    {
        GM_DEBUG(AST_TAG, "type_name GM_MALLOC fail\n");
        n->type_name = elem_type->type_name;
    }
    else
    {
        GM_SPRINTF(type_name, "%s[]", elem_type->type_name);
        n->type_name = ast_string_alloc(type_name, type_name_len);
        GM_FREE(type_name);
    }

    n->type = ASTNODE_TYPE;
    n->kind = TYPE_ARRAY;
    n->data.array.elem_type = elem_type;
    n->data.array.size = size;
    n->type_size = elem_type->type_size * size;

    return n;
}

GM_PUBLIC GM_PUBLIC ast_identifier_node* create_ast_identifier_node(gm_char_t* name)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);
    ast_identifier_node* n = GM_NULL;
    n = (ast_identifier_node*)ast_node_alloc(sizeof(ast_identifier_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc fail\n");
        return n;
    }

    n->type = ASTNODE_IDENTIFIER;
    n->name = name;

    return n;
}


GM_PUBLIC ast_var_decl_node* create_ast_var_decl_node(ast_type_node* var_type,
    ast_identifier_node* var_name, astnode* init_value)
{
    GM_PARAM_CHECK(GM_NULL == var_type, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == var_name, GM_NULL);

    ast_var_decl_node* n = GM_NULL;
    n = (ast_var_decl_node*)ast_node_alloc(sizeof(ast_var_decl_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_VARIABLE_DECL;
    n->var_type = var_type;
    n->var_name = var_name;
    n->init_value = init_value;

    return n;
}

GM_PUBLIC ast_func_decl_node* create_ast_func_decl_node(
    ast_type_node* return_type, ast_identifier_node* func_name,
    astnode* params, astnode* body, scope *func_scope)
{
    GM_PARAM_CHECK(GM_NULL == return_type, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == func_name, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == params, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == func_scope, GM_NULL);

    ast_func_decl_node* n = GM_NULL;
    n = (ast_func_decl_node*)ast_node_alloc(sizeof(ast_func_decl_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_FUNCTION_DECL;
    n->return_type = return_type;
    n->func_name = func_name;
    n->params = params;
    n->body = body;
    n->func_scope = func_scope;

    return n;
}


GM_PUBLIC ast_return_stmt_node* create_ast_return_stmt_node(astnode *expr)
{
    ast_return_stmt_node* n = GM_NULL;
    n = (ast_return_stmt_node*)ast_node_alloc(sizeof(ast_return_stmt_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_RETURN_STMT;
    n->expr = expr;

    return n;
}


GM_PUBLIC ast_unary_expr_node* create_ast_unary_expr_node(OPERATOR_TYPE_E op,
    astnode* operand)
{
    GM_PARAM_CHECK(GM_NULL == operand, GM_NULL);

    ast_unary_expr_node* n = GM_NULL;
    n = (ast_unary_expr_node*)ast_node_alloc(sizeof(ast_unary_expr_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_UNARY_EXPR;
    n->op = op;
    n->operand = operand;
    n->expr_type = GM_NULL;

    return n;
}

GM_PUBLIC ast_binary_expr_node* create_ast_binary_expr_node(OPERATOR_TYPE_E op,
    astnode* left, astnode* right)
{
    GM_PARAM_CHECK(GM_NULL == left, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == right, GM_NULL);

    ast_binary_expr_node* n = GM_NULL;
    n = (ast_binary_expr_node*)ast_node_alloc(sizeof(ast_binary_expr_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_BINARY_EXPR;
    n->op = op;
    n->left = left;
    n->right = right;
    n->expr_type = GM_NULL;

    return n;
}


GM_PUBLIC ast_var_ref_node* create_ast_var_ref_node(ast_identifier_node* var)
{
    GM_PARAM_CHECK(GM_NULL == var, GM_NULL);

    ast_var_ref_node* n = GM_NULL;
    n = (ast_var_ref_node*)ast_node_alloc(sizeof(ast_var_ref_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_VAR_REF;
    n->var = var;
    n->expr_type = GM_NULL;

    return n;
}

GM_PUBLIC ast_func_call_node* create_ast_func_call_node(astnode* func,
    ast_container_node* args)
{
    GM_PARAM_CHECK(GM_NULL == func, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == args, GM_NULL);

    ast_func_call_node* n = GM_NULL;
    n = (ast_func_call_node*)ast_node_alloc(sizeof(ast_func_call_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_FUNCTION_CALL;
    n->func = func;
    n->args = args;
    n->expr_type = GM_NULL;

    return n;
}


GM_PUBLIC ast_array_subsrcipt_node* create_ast_array_subsrcipt_node(
    astnode* array, astnode* index)
{
    GM_PARAM_CHECK(GM_NULL == array, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == index, GM_NULL);

    ast_array_subsrcipt_node* n = GM_NULL;
    n = (ast_array_subsrcipt_node*)ast_node_alloc(sizeof(ast_array_subsrcipt_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_ARRAY_SUBSCRIPT;
    n->array = array;
    n->index = index;
    n->expr_type = GM_NULL;

    return n;
}

GM_PUBLIC ast_literal_expr_node* create_literal_char_val(gm_char_t char_val, gm_char_t *text)
{
    GM_PARAM_CHECK(GM_NULL == text, GM_NULL);

    ast_literal_expr_node* n = GM_NULL;
    n = (ast_literal_expr_node*)ast_node_alloc(sizeof(ast_literal_expr_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_LITERAL_EXPR;
    n->literal_type = LITERAL_CHAR;
    n->expr_type = g_type_pool->basic_char;
    n->text = text;
    n->value.char_val = char_val;

    return n;
}

GM_PUBLIC ast_literal_expr_node* create_literal_string_val(gm_char_t* string_val, gm_char_t *text)
{
    GM_PARAM_CHECK(GM_NULL == text, GM_NULL);

    ast_literal_expr_node* n = GM_NULL;
    n = (ast_literal_expr_node*)ast_node_alloc(sizeof(ast_literal_expr_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_LITERAL_EXPR;
    n->literal_type = LITERAL_STRING;
    n->expr_type = g_type_pool->string;
    n->text = text;
    n->value.string_val = string_val;

    return n;
}

GM_PUBLIC ast_literal_expr_node* create_literal_int_val(gm_int32_t int_val, gm_char_t *text)
{
    GM_PARAM_CHECK(GM_NULL == text, GM_NULL);

    ast_literal_expr_node* n = GM_NULL;
    n = (ast_literal_expr_node*)ast_node_alloc(sizeof(ast_literal_expr_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_LITERAL_EXPR;
    n->literal_type = LITERAL_INT;
    n->expr_type = g_type_pool->basic_int;
    n->text = text;
    n->value.int_val = int_val;

    return n;
}

GM_PUBLIC ast_literal_expr_node* create_literal_double_val(gm_double_t double_val, gm_char_t *text)
{
    GM_PARAM_CHECK(GM_NULL == text, GM_NULL);

    ast_literal_expr_node* n = GM_NULL;
    n = (ast_literal_expr_node*)ast_node_alloc(sizeof(ast_literal_expr_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(AST_TAG, "n ast_node_alloc\n");
        return n;
    }

    n->type = ASTNODE_LITERAL_EXPR;
    n->literal_type = LITERAL_DOUBLE;
    n->expr_type = g_type_pool->basic_double;
    n->text = text;
    n->value.double_val = double_val;

    return n;
}


GM_PUBLIC ast_t* ast_init(gm_void_t)
{
    if(g_ast)
    {
        return g_ast;
    }

    g_ast = (ast_t*)GM_MALLOC(sizeof(ast_t));
    if(GM_NULL == g_ast)
    {
        GM_DEBUG(AST_TAG, "g_ast GM_MALLOC fail\n");
        return GM_NULL;
    }

    g_ast->root = GM_NULL;
    g_ast->astnode_pool = gm_region_create(REGION_SIZE);
    g_ast->string_pool = gm_string_table_create();
    g_ast->type_pool = type_pool_create();

    return g_ast;
}

GM_PUBLIC gm_bool_t ast_destroy(ast_t *t)
{
    GM_PARAM_CHECK(GM_NULL == t, GM_FALSE);

    type_pool_destroy(t->type_pool);
    gm_region_destroy(t->astnode_pool);
    gm_string_table_destroy(t->string_pool);
    t->root = GM_NULL;
    t = GM_NULL;

    return GM_TRUE;
}

GM_PUBLIC gm_size_t get_pointer_size(gm_size_t system_32_or_64)
{
    // 32/8或者 64/8
    return system_32_or_64 >> 3;
}


gm_bool_t ast_builder_test()
{
    // 构建: int main() { return 1234; }
    ast_t *tree = ast_init();
    tree->root = create_program_node();

    type_pool_t *p = type_pool_create();

    // 创建main函数
    ast_type_node* return_type = create_basic_type_node(BASIC_INT, "int");
    ast_identifier_node* func_name = create_ast_identifier_node("main");
    astnode* params = create_param_list_node(); // 空参数列表
    astnode* body = create_block_stmt_node(); // 函数体

    ast_literal_expr_node* return_value = create_literal_int_val(1234, "1234");
    astnode* return_value_astnode = create_wrap_astnode(
        ASTNODE_LITERAL_EXPR, return_value);

    ast_return_stmt_node* return_stmt = create_ast_return_stmt_node(return_value_astnode);

    astnode* return_stmt_astnode = create_wrap_astnode(
        ASTNODE_RETURN_STMT, return_stmt);
    container_add_child(body, return_stmt_astnode);

    ast_func_decl_node* main_func = create_ast_func_decl_node(return_type,
        func_name, params, body, GM_NULL);
    astnode* main_func_astnode = create_wrap_astnode(ASTNODE_FUNCTION_DECL, main_func);

    // 将函数声明添加到程序
    container_add_child(tree->root, main_func_astnode);
    
    ast_destroy(tree);

    return GM_TRUE;
}

