

#include "parser.h"

GM_LOCAL Parser *g_parser = GM_NULL;


typedef struct Declarator {
    gm_char_t* name;            // 声明名称
    // Type* type;            // 完整类型信息
    gm_bool_t isFunction;       // 是否为函数声明符
    gm_bool_t isVariable;
    gm_bool_t isPointer;
    gm_bool_t isArray;

    gm_int8_t array_dis;
    gm_int8_t pointer_dis;
} Declarator;


astnode* parse_block_stmt(Parser *parser);


Declarator* create_declarator()
{
    Declarator *d = GM_NULL;
    d = (Declarator*)GM_MALLOC(sizeof(Declarator));
    if(GM_NULL == d)
    {
        GM_DEBUG(PARSER_TAG, "d GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)d, 0, sizeof(Declarator));
    return d;
}

// 类型说明符解析
GM_LOCAL gm_bool_t try_parse_type_specifier(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_FALSE);
    Token *t = GM_NULL;
    gm_bool_t status = GM_FALSE;
    gm_bool_t is_base_type = GM_FALSE;

    // 解析const, static等
    for( ; ; )
    {
        t = get_cur_token();
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_FALSE;
        }

        if(t->type == TOKEN_CONST)
        {
            get_next_token();
        }
        else if(t->type == TOKEN_STATIC)
        {
            get_next_token();
        }
        else
        {
            break;
        }
    }

    // 检查类型，基础类型和用户定义类型
    is_base_type = token_is_base_type(t->type);
    if(is_base_type)
    {
        status = GM_TRUE;
        get_next_token();
    }
    else if(t->type == TOKEN_IDENTIFY)
    {
        if(1)
        {
            // 检查是否为typedef类型, 需要查表
            status = GM_TRUE;
        }
        else
        {
            status = GM_FALSE;
            // 错误,使用了未定义类型
            GM_DEBUG(PARSER_TAG, "Error: unknow type name: '%s'\n", t->text);
        }
    }
    else
    {
        status = GM_FALSE;
        // 错误,没有类型
        // GM_DEBUG(PARSER_TAG, "expect type specifier, but token is : %s\n", t->name);
    }

    return status;
}


// ​声明符解析，比如指针，数组，函数
GM_LOCAL gm_bool_t try_parse_declarator(Parser *parser, Declarator *d)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == d, GM_FALSE);
    Token *t = GM_NULL;
    gm_char_t *name = GM_NULL;
    gm_bool_t isFunction = GM_FALSE;
    gm_bool_t isVariable = GM_FALSE;
    gm_bool_t isPointer = GM_FALSE;
    gm_bool_t isArray = GM_FALSE;

    gm_int8_t array_dis = 0;
    gm_int8_t pointer_dis = 0;;


    // 1、解析前缀，尝试解析指针，可能没有
    for( ; ; )
    {
        t = get_cur_token();
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_FALSE;
        }

        if(t->type == TOKEN_ASTERISK)
        {
            isPointer = GM_TRUE;
            pointer_dis++;
            get_next_token();
        }
        else
        {
            break;
        }
    }

    // 2、解析标识符，必须要有
    if((t->type == TOKEN_IDENTIFY))
    {
        name = t->text;
        get_next_token();
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a identify, but token is '%s'\n", t->text);
        return GM_FALSE;
    }

    // 3、解析后缀，尝试解析函数，数组，可能没有
    t = get_cur_token();
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
        return GM_FALSE;
    }
    if(t->type == TOKEN_LBRACKET)
    {
        isFunction = GM_TRUE;
    }
    else if(t->type == TOKEN_LPAREN)
    {
        isVariable = GM_TRUE;
        isArray = GM_TRUE;
    }
    else if((t->type == TOKEN_SEMICOLON) || (t->type == TOKEN_ASSIGN))
    {
        isVariable = GM_TRUE;
    }

    if(isFunction || isVariable)
    {
        d->name = t->text;
        d->isFunction = isFunction;
        d->isVariable = isVariable;
    }

    return GM_TRUE;
}


GM_LOCAL ast_type_node* parse_type_specifier_and_declarator(Parser *parser,
    Token *name_token, gm_bool_t *status)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == name_token, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == status, GM_NULL);

    ast_type_node* specifier_type = GM_NULL;
    // ast_type_node* basic_type = GM_NULL;
    // ast_type_node* pointer_type = GM_NULL;
    // ast_type_node* array_type = GM_NULL;

    Token *t = GM_NULL;
    gm_bool_t is_base_type = GM_FALSE;

    // gm_char_t *name = GM_NULL;
    gm_bool_t isFunction = GM_FALSE;
    gm_bool_t isVariable = GM_FALSE;
    gm_bool_t isPointer = GM_FALSE;
    gm_bool_t isArray = GM_FALSE;

    gm_int8_t array_dis = 0;
    gm_int8_t pointer_dis = 0;
    gm_size_t type_size = 0;

    // 解析const, static等
    for( ; ; )
    {
        t = get_cur_token();
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_FALSE;
        }

        if(t->type == TOKEN_CONST)
        {
            get_next_token();
        }
        else if(t->type == TOKEN_STATIC)
        {
            get_next_token();
        }
        else
        {
            break;
        }
    }

    // 检查类型，基础类型和用户定义类型
    is_base_type = token_is_base_type(t->type);
    if(is_base_type)
    {
        specifier_type = create_basic_type_node_from_pool(t->type);

        get_next_token();
    }
    else if(t->type == TOKEN_IDENTIFY)
    {
        if(1)
        {
            // 检查是否为typedef类型, 需要查表
            *status = GM_TRUE;
        }
        else
        {
            *status = GM_FALSE;
            // 错误,使用了未定义类型
            GM_DEBUG(PARSER_TAG, "Error: unknow type name: '%s'\n", t->text);
            return GM_NULL;
        }
    }
    else
    {
        *status = GM_FALSE;
        // 错误,没有类型
        // GM_DEBUG(PARSER_TAG, "expect type specifier, but token is : %s\n", t->name);
        return GM_NULL;
    }

    // 1、解析前缀，尝试解析指针，可能没有
    for( ; ; )
    {
        t = get_cur_token();
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_NULL;
        }

        if(t->type == TOKEN_ASTERISK)
        {
            get_next_token();
            isPointer = GM_TRUE;
            pointer_dis++;
            specifier_type = create_pointer_type_node(specifier_type);
        }
        else
        {
            break;
        }
    }

    // 2、解析标识符，必须要有
    if((t->type == TOKEN_IDENTIFY))
    {
        name_token->text = t->text;
        get_next_token();
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a identify, but token is %s \n", t->text);
        return GM_FALSE;
    }

    *status = GM_TRUE;

    // 3、解析后缀，尝试解析函数，数组，可能没有
    t = get_cur_token();
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
        return GM_FALSE;
    }
    if(t->type == TOKEN_LBRACKET)
    {
        isFunction = GM_TRUE;
    }
    else if(t->type == TOKEN_LPAREN)
    {
        isVariable = GM_TRUE;
        isArray = GM_TRUE;
    }
    else if(t->type == TOKEN_SEMICOLON)
    {
        isVariable = GM_TRUE;
    }

    if(isFunction || isVariable)
    {
        *status = GM_TRUE;
    }

    return specifier_type;
}

/********************* */
// Expression -> Term (AddOp Term)*

// 解析表达式的项
astnode* parse_term(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    Token *t = GM_NULL;
    ast_literal_expr_node *value = GM_NULL;
    ast_identifier_node *ident = GM_NULL;
    ast_var_ref_node *var_ref = GM_NULL;
    astnode *n = GM_NULL;

    t = get_cur_token();
    if(t->type == TOKEN_INT_CONST)
    {
        get_next_token();
        value = create_literal_int_val(t->data.int_data, t->text);
        n = create_wrap_astnode(ASTNODE_LITERAL_EXPR, value);
    }
    else if(t->type == TOKEN_STRING_CONST)
    {
        get_next_token();
        value = create_literal_string_val(t->data.string_data, t->text);
        n = create_wrap_astnode(ASTNODE_LITERAL_EXPR, value);
    }

    else if(t->type == TOKEN_IDENTIFY)
    {
        get_next_token();
        ident = create_ast_identifier_node(t->text);
        var_ref = create_ast_var_ref_node(ident);
        n = create_wrap_astnode(ASTNODE_VAR_REF, var_ref);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a expr, but token is '%s'\n", get_cur_token()->text);
    }

    return n;
}


// 简单的表达式，识别常量，变量，运算
astnode* parse_expression(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    Token *t = GM_NULL;
    gm_bool_t status = GM_FALSE;
    astnode *expr = GM_NULL;
    astnode *expr_left = GM_NULL;
    astnode *expr_right = GM_NULL;
    ast_type_node *expr_type = GM_NULL;
    ast_binary_expr_node *binary_expr = GM_NULL;

    expr = parse_term(parser);
    if(GM_NULL == expr)
    {
        GM_DEBUG(PARSER_TAG, "parse_term fail\n");
        return GM_NULL;
    }

    for(;;)
    {
        t = get_cur_token();

        if(t->type == TOKEN_ADD)
        {
            get_next_token();
            expr_left = expr;   // 更新左边的表达式
            expr_right = parse_term(parser);

            binary_expr = create_ast_binary_expr_node(OP_ADD,
                expr_left, expr_right);

            expr_type = infer_binary_expr_node(binary_expr);
            if(expr_type)
            {
                binary_expr->expr_type = expr_type;
            }
            expr = create_wrap_astnode(ASTNODE_BINARY_EXPR, binary_expr);

            expr_right = GM_NULL;   // 右边表达式置空
        }
        else if(t->type == TOKEN_SUB)
        {
            get_next_token();
            expr_left = expr;   // 更新左边的表达式
            expr_right = parse_term(parser);

            binary_expr = create_ast_binary_expr_node(OP_SUB,
                expr_left, expr_right);

            expr_type = infer_binary_expr_node(binary_expr);
            if(expr_type)
            {
                binary_expr->expr_type = expr_type;
            }
            expr = create_wrap_astnode(ASTNODE_BINARY_EXPR, binary_expr);

            expr_right = GM_NULL;   // 右边表达式置空
        }
        else if(t->type == TOKEN_ASSIGN)
        {
            get_next_token();
            expr_left = expr;   // 更新左边的表达式
            expr_right = parse_expression(parser);

            binary_expr = create_ast_binary_expr_node(OP_ASSIGN,
                expr_left, expr_right);

            expr_type = infer_binary_expr_node(binary_expr);
            if(expr_type)
            {
                binary_expr->expr_type = expr_type;
            }
            expr = create_wrap_astnode(ASTNODE_BINARY_EXPR, binary_expr);

            expr_right = GM_NULL;   // 右边表达式置空
        }
        else
        {
            break;
        }

    }

    return expr;
}


astnode* parse_if_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ast_if_stmt_node *if_stmt = GM_NULL;
    astnode *if_astnode = GM_NULL;


    return if_astnode;
}

astnode* parse_for_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *for_astnode = GM_NULL;


    return for_astnode;
}

astnode* parse_while_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *while_astnode = GM_NULL;


    return while_astnode;
}

astnode* parse_return_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    astnode* expr_astnode = GM_NULL;
    astnode* return_stmt_astnode = GM_NULL;
    ast_return_stmt_node* return_stmt = GM_NULL;
    gm_bool_t status = GM_FALSE;

    status = expect_token(TOKEN_RETURN);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect 'return', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    expr_astnode = parse_expression(parser);
    if(GM_NULL == expr_astnode)
    {
        GM_DEBUG(PARSER_TAG, "parse_expression fail\n");
        return GM_NULL;
    }

    status = expect_token(TOKEN_SEMICOLON);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a ',', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    return_stmt = create_ast_return_stmt_node(expr_astnode);

    return_stmt_astnode = create_wrap_astnode(ASTNODE_RETURN_STMT, return_stmt);

    return return_stmt_astnode;
}

astnode* parse_stmt_eof(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *n = GM_NULL;


    return n;
}

astnode* parse_typedef_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *n = GM_NULL;


    return n;
}

astnode* parse_type_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *n = GM_NULL;


    return n;
}

astnode* parse_var_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    Token *t = GM_NULL;
    Token name_token = {0};

    gm_bool_t status = GM_FALSE;

    ast_type_node* var_type = GM_NULL;
    ast_identifier_node* var_name = GM_NULL;
    astnode* init_value = GM_NULL;

    ast_var_decl_node *var = GM_NULL;
    astnode *var_astnode = GM_NULL;

    // 类型
    var_type = parse_type_specifier_and_declarator(parser, &name_token, &status);
    if((GM_FALSE == status) || (GM_NULL == var_type))
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier_and_declarator fail\n");
        return GM_NULL;
    }

    // 检查是否重定义
    status = check_redefinition(parser->table->current, name_token.text);
    if(status)
    {
        GM_DEBUG(PARSER_TAG, "var \"%s\" redefinition\n", name_token.text);
        return GM_NULL;
    }

    // 函数名
    var_name = create_ast_identifier_node(name_token.text);

    t = get_cur_token();
    if(t->type == TOKEN_ASSIGN)
    {
        get_next_token();
        init_value = parse_expression(parser);
        if(GM_NULL == init_value)
        {
            GM_DEBUG(PARSER_TAG, "parse_expression fail\n");
            return GM_NULL;
        }
    }
    status = expect_token(TOKEN_SEMICOLON);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a ';', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    var = create_ast_var_decl_node(var_type, var_name, init_value);
    var_astnode = create_wrap_astnode(ASTNODE_VARIABLE_DECL, var);

    // 收集该变量
    symbol_table_collect_symbol(parser->table, var_name->name,
        SYMBOL_TMP_VAR, var, var_type->type_size);

    return var_astnode;
}

astnode* parse_func_param_list(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    Token *t = GM_NULL;
    Token name_token = {0};
    gm_bool_t status = GM_FALSE;
    ast_type_node *var_type = GM_NULL;
    ast_identifier_node *var_name = GM_NULL;
    ast_var_decl_node *var = GM_NULL;
    astnode *var_astnode = GM_NULL;
    astnode *params = GM_NULL;

    params = create_param_list_node();

    for(;;)
    {
        var_type = parse_type_specifier_and_declarator(parser, &name_token, &status);
        if(GM_FALSE == status)
        {
            break;
        }

        // 检查是否重定义
        status = check_redefinition(parser->table->current, name_token.text);
        if(status)
        {
            GM_DEBUG(PARSER_TAG, "var \"%s\" redefinition\n", name_token.text);
            return GM_NULL;
        }

        var_name = create_ast_identifier_node(name_token.text);
        var = create_ast_var_decl_node(var_type, var_name, GM_NULL);

        var_astnode = create_wrap_astnode(ASTNODE_VARIABLE_DECL, var);
        container_add_child(params, var_astnode);

        // 收集该变量
        symbol_table_collect_symbol(parser->table,
            var_name->name, SYMBOL_FUNC_ARG_VAR, var, var_type->type_size);

        // 右括号退出
        t = get_cur_token();
        if(t->type == TOKEN_RBRACKET)
        {
            status = GM_TRUE;
            break;
        }
        else if(t->type == TOKEN_COMMA)
        {
            expect_token(TOKEN_COMMA);
        }
        else    // 不是逗号的，语法错误
        {
            return GM_NULL;
        }
    }

    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier_and_declarator fail\n");
    }

    return params;
}

astnode* parse_stmt_by_type(Parser *parser, Token *t)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == t, GM_NULL);

    astnode *stmt_astnode = GM_NULL;
    gm_bool_t status = GM_FALSE;

    // 语句关键字
    switch (t->type)
    {
        case TOKEN_IF:
            stmt_astnode = parse_if_stmt(parser);
            break;
        case TOKEN_FOR:
            stmt_astnode = parse_for_stmt(parser);
            break;
        case TOKEN_WHILE:
            stmt_astnode = parse_while_stmt(parser);
            break;
        case TOKEN_RETURN:
            stmt_astnode = parse_return_stmt(parser);
            break;
        case TOKEN_INT:
        case TOKEN_CHAR:
            stmt_astnode = parse_var_declaration(parser);
            break;
        case TOKEN_INT_CONST:
        case TOKEN_IDENTIFY:
            stmt_astnode = parse_expression(parser);
            status = expect_token(TOKEN_SEMICOLON);
            if(GM_FALSE == status)
            {
                GM_DEBUG(PARSER_TAG, "Error: expect a ',', but token is '%s'\n", get_cur_token()->text);
                return GM_NULL;
            }
            break;
    }

    return stmt_astnode;
}

astnode* parse_block_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    Token *t = GM_NULL;
    astnode *body = GM_NULL;
    astnode *stmt_astnode = GM_NULL;

    body = create_block_stmt_node();

    for( ; ; )
    {
        t = get_cur_token();
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_NULL;
        }

        if(t->type == TOKEN_RBRACE)
        {
            break;
        }

        stmt_astnode = parse_stmt_by_type(parser, t);
        if(GM_NULL == stmt_astnode)
        {
            GM_DEBUG(PARSER_TAG, "parse fail\n");
            return GM_NULL;
        }

        container_add_child(body, stmt_astnode);
    }

    return body;
}

// 解析函数声明或者调用
astnode* parse_func_declare_or_def(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    Token *t = GM_NULL;
    Token name_token = {0};

    gm_bool_t status = GM_FALSE;
    gm_size_t type_size = 0;
    ast_type_node *return_type = GM_NULL;
    ast_identifier_node *func_name = GM_NULL;
    astnode *params = GM_NULL;
    astnode *body = GM_NULL;
    ast_func_decl_node *func = GM_NULL;
    astnode *func_astnode = GM_NULL;

    scope *new_scope = GM_NULL;
    scope *current_scope = GM_NULL;
    symbol_table_t *func_symbol_table = GM_NULL;

    // 返回值类型
    return_type = parse_type_specifier_and_declarator(parser, &name_token, &status);
    if((GM_FALSE == status) || (GM_NULL == return_type))
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier_and_declarator fail\n");
        return GM_NULL;
    }

    // TODO：可增加函数名查重检查，注意函数重载
    // 检查是否重定义
    status = check_redefinition(parser->table->current, name_token.text);
    if(status)
    {
        GM_DEBUG(PARSER_TAG, "var \"%s\" redefinition\n", name_token.text);
        return GM_NULL;
    }

    // 函数名
    func_name = create_ast_identifier_node(name_token.text);

    status = expect_token(TOKEN_LBRACKET);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a '(', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    current_scope = parser->table->current;
    new_scope = enter_new_scope(current_scope, func_name->name);

    // 解析函数参数
    params = parse_func_param_list(parser);
    if(GM_NULL == params)
    {
        GM_DEBUG(PARSER_TAG, "parse_func_param_list fail\n");
        return GM_NULL;
    }

    t = expect_token(TOKEN_RBRACKET);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a ')', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    t = get_cur_token();
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
    }
    if(t->type == TOKEN_SEMICOLON)
    {
        // 函数声明
        // child = create_astnode();
    }
    else if(t->type == TOKEN_LBRACE)
    {
        get_next_token();

        // 函数定义,块语句解析
        body = parse_block_stmt(parser);
        if(GM_NULL == body)
        {
            return GM_NULL;
        }

        status = expect_token(TOKEN_RBRACE);
        if(GM_FALSE == status)
        {
            GM_DEBUG(PARSER_TAG, "Error: expect a '}', but token is '%s'\n", get_cur_token()->text);
            return GM_NULL;
        }
    }

    exit_current_scope(new_scope);
    parser->table->current = current_scope;

    func = create_ast_func_decl_node(return_type, func_name, params, body, new_scope);
    func_astnode = create_wrap_astnode(ASTNODE_FUNCTION_DECL, func);

    // 收集函数名，可拓展函数重载
    symbol_table_collect_symbol(parser->table, func_name->name,
         SYMBOL_FUNC, func, return_type->type_size);

    return func_astnode;
}


GlobalStmtType indentify_global_stmt_type(Parser* parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    GlobalStmtType type = STMT_UNKNOWN;
    Token *cur = GM_NULL;
    Token *tmp = GM_NULL;
    gm_bool_t status = GM_FALSE;
    Declarator d = {0};

    cur = get_cur_token();
    if(GM_NULL == cur)
    {
        GM_DEBUG(PARSER_TAG, "get_next_token fail\n");
        return STMT_UNKNOWN;
    }

    if(cur->type == TOKEN_EOF)
    {
        return STMT_EOF;
    }

    if(cur->type == TOKEN_TYPEDEF)
    {
        return STMT_TYPEDEF;
    }

    if(cur->type == TOKEN_STRUCT || cur->type == TOKEN_ENUM)
    {
        return STMT_TYPE_DEF;
    }

    // 保存当前token;
    tmp = cur;

    status = try_parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        return STMT_UNKNOWN;
    }

    status = try_parse_declarator(parser, &d);
    if(GM_FALSE == status)
    {
        return STMT_UNKNOWN;
    }

    if(d.isFunction)
    {
        reset_cur_token(tmp);
        return STMT_FUNC_DECL_DEF;
    }
    else if(d.isVariable)
    {
        reset_cur_token(tmp);
        return STMT_VAR_DECL;
    }

    return STMT_UNKNOWN;
}

astnode *parse_global_stmt_type(Parser* parser, GlobalStmtType type)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    astnode *n = GM_NULL;
    switch(type)
    {
        case STMT_VAR_DECL:
            n = parse_var_declaration(parser);
            break;

        case STMT_TYPE_DEF:
            n = parse_type_declaration(parser);
            break;

        case STMT_FUNC_DECL_DEF:
            n = parse_func_declare_or_def(parser);
            break;

        case STMT_TYPEDEF:
            n = parse_typedef_stmt(parser);
            break;

        case STMT_EOF:
            n = parse_stmt_eof(parser);
            break;
        
        case STMT_UNKNOWN:
            n = GM_NULL;
            break;
    }

    return n;
}


gm_bool_t parser_print(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_FALSE);
    GM_DEBUG(PARSER_TAG, "stmt_num is %d\n", parser->stmt_num);
}



GM_PUBLIC Parser* parser_init(gm_void_t)
{
    if(g_parser)
    {
        return g_parser;
    }

    g_parser = (Parser*)GM_MALLOC(sizeof(Parser));
    if(GM_NULL == g_parser)
    {
        GM_DEBUG(PARSER_TAG, "g_parser GM_MALLOC fail\n");
        return g_parser;
    }

    GM_MEMSET((gm_void_t*)g_parser, 0, sizeof(Parser));

    g_parser->tree = ast_init();
    g_parser->table = symbol_table_init("test.c" , REGION_SIZE);

    return g_parser;
}

GM_PUBLIC gm_bool_t parser_destroy(Parser *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    ast_destroy(p->tree);
    symbol_table_destroy(p->table);
    p = GM_NULL;

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t parser_analysis(gm_void_t)
{
    GM_PARAM_CHECK(GM_NULL == g_parser, GM_FALSE);
    GM_DEBUG(PARSER_TAG, "start\n");

    astnode *n = GM_NULL;
    g_parser->tree->root = create_program_node();

    GlobalStmtType cur_type = STMT_UNKNOWN;

    for( ; ; )
    {
        cur_type = indentify_global_stmt_type(g_parser);
        n = parse_global_stmt_type(g_parser, cur_type);
        if(GM_NULL == n)
        {
            break;
        }

        GM_DEBUG(PARSER_TAG, "create astnode\n");
        g_parser->stmt_num++;
        container_add_child(g_parser->tree->root, n);
    }

    GM_DEBUG(PARSER_TAG, "ast tree build success!\n\n");

    parser_print(g_parser);

    GM_DEBUG(PARSER_TAG, "finish\n");
    return GM_TRUE;
}

