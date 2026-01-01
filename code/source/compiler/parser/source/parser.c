/**********************************************************
 * 文件名称: parser.c
 * 文件功能: 语法分析的具体实现
 * 
 * 【实现概述】
 * 1. 通过预识别全局语句类型，进行分派，然后在对应的语句类型进行分析
 * 2. 采用递归下降分析法进行语法分析
 * 3. 在进行语法分析时，遇到变量，函数等符号信息需要记录到符号表中
 * 
 * 【核心算法】
 * 1. 递归下降分析法
 * 
 * 【性能考虑】
 * 1. 略
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#include "parser.h"

// 声明符定义，用于预识别
typedef struct Declarator
{
    gm_char_t* name;            // 声明名称
    // Type* type;              // 完整类型信息
    gm_bool_t isFunction;       // 是否为函数声明符
    gm_bool_t isVariable;
    gm_bool_t isPointer;
    gm_bool_t isArray;

    gm_int8_t array_dis;
    gm_int8_t pointer_dis;
} Declarator;


// 类型说明符解析
GM_LOCAL gm_bool_t try_parse_type_specifier(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_FALSE);

    token_t *t = GM_NULL;
    // 解析const, static等
    while(1)
    {
        t = get_cur_token();
        if(!t)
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
    gm_bool_t status = GM_FALSE;
    gm_bool_t is_base_type = token_is_base_type(t->type);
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
GM_LOCAL gm_bool_t try_parse_declarator(parser_t *parser, Declarator *d)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == d, GM_FALSE);

    token_t *t = GM_NULL;
    gm_int8_t pointer_dis = 0;;
    gm_bool_t isPointer = GM_FALSE;
    // 1、解析前缀，尝试解析指针，可能没有
    while(1)
    {
        t = get_cur_token();
        if(!t)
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
        get_next_token();
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a identify, but token is '%s'\n", t->text);
        return GM_FALSE;
    }

    // 3、解析后缀，尝试解析函数，数组，可能没有
    t = get_cur_token();
    if(!t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
        return GM_FALSE;
    }

    gm_bool_t isFunction = GM_FALSE;
    gm_bool_t isVariable = GM_FALSE;
    gm_bool_t isArray = GM_FALSE;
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

// 解析类型说明符和声明符
GM_LOCAL ast_type_node* parse_type_specifier_and_declarator(parser_t *parser,
    token_t *name_token, gm_bool_t *status)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == name_token, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == status, GM_NULL);

    token_t *t = GM_NULL;
    // 解析const, static等
    while(1)
    {
        t = get_cur_token();
        if(!t)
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

    ast_type_node* specifier_type = GM_NULL;
    // 检查类型，基础类型和用户定义类型
    if(token_is_base_type(t->type))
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

    gm_bool_t isPointer = GM_FALSE;
    gm_int8_t pointer_dis = 0;
    // 1、解析前缀，尝试解析指针，可能没有
    while(1)
    {
        t = get_cur_token();
        if(!t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_NULL;
        }

        if(t->type == TOKEN_ASTERISK)
        {
            get_next_token();
            isPointer = GM_TRUE;
            pointer_dis++;
            specifier_type = create_pointer_type_node(parser->tree, specifier_type);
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
    if(!t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
        return GM_FALSE;
    }

    gm_bool_t isFunction = GM_FALSE;
    gm_bool_t isVariable = GM_FALSE;
    gm_bool_t isArray = GM_FALSE;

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
GM_LOCAL astnode* parse_term(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    astnode *n = GM_NULL;
    ast_literal_expr_node *value = GM_NULL;
    token_t *t = get_cur_token();
    if(t->type == TOKEN_INT_CONST)
    {
        get_next_token();
        value = create_literal_int_val(parser->tree, t->data.int_data, t->text);
        n = create_wrap_astnode(parser->tree, ASTNODE_LITERAL_EXPR, value);
    }
    else if(t->type == TOKEN_STRING_CONST)
    {
        get_next_token();
        value = create_literal_string_val(parser->tree, t->data.string_data, t->text);
        n = create_wrap_astnode(parser->tree, ASTNODE_LITERAL_EXPR, value);
    }

    else if(t->type == TOKEN_IDENTIFY)
    {
        get_next_token();
        ast_identifier_node *ident = create_ast_identifier_node(parser->tree, t->text);
        ast_var_ref_node *var_ref = create_ast_var_ref_node(parser->tree, ident);
        n = create_wrap_astnode(parser->tree, ASTNODE_VAR_REF, var_ref);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a expr, but token is '%s'\n", get_cur_token()->text);
    }

    return n;
}

// 简单的表达式，识别常量，变量，运算
GM_LOCAL astnode* parse_expression(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    astnode *expr = parse_term(parser);
    if(!expr)
    {
        GM_DEBUG(PARSER_TAG, "parse_term fail\n");
        return GM_NULL;
    }

    token_t *t = GM_NULL;
    astnode *expr_left = GM_NULL;
    astnode *expr_right = GM_NULL;
    ast_type_node *expr_type = GM_NULL;
    ast_binary_expr_node *binary_expr = GM_NULL;
    while(1)
    {
        t = get_cur_token();
        if(t->type == TOKEN_ADD)
        {
            get_next_token();
            expr_left = expr;   // 更新左边的表达式
            expr_right = parse_term(parser);

            binary_expr = create_ast_binary_expr_node(parser->tree, OP_ADD,
                expr_left, expr_right);

            expr_type = infer_binary_expr_node(binary_expr);
            if(expr_type)
            {
                binary_expr->expr_type = expr_type;
            }
            expr = create_wrap_astnode(parser->tree, ASTNODE_BINARY_EXPR, binary_expr);

            expr_right = GM_NULL;   // 右边表达式置空
        }
        else if(t->type == TOKEN_SUB)
        {
            get_next_token();
            expr_left = expr;   // 更新左边的表达式
            expr_right = parse_term(parser);

            binary_expr = create_ast_binary_expr_node(parser->tree, OP_SUB,
                expr_left, expr_right);

            expr_type = infer_binary_expr_node(binary_expr);
            if(expr_type)
            {
                binary_expr->expr_type = expr_type;
            }
            expr = create_wrap_astnode(parser->tree, ASTNODE_BINARY_EXPR, binary_expr);

            expr_right = GM_NULL;   // 右边表达式置空
        }
        else if(t->type == TOKEN_ASSIGN)
        {
            get_next_token();
            expr_left = expr;   // 更新左边的表达式
            expr_right = parse_expression(parser);

            binary_expr = create_ast_binary_expr_node(parser->tree, OP_ASSIGN,
                expr_left, expr_right);

            expr_type = infer_binary_expr_node(binary_expr);
            if(expr_type)
            {
                binary_expr->expr_type = expr_type;
            }
            expr = create_wrap_astnode(parser->tree, ASTNODE_BINARY_EXPR, binary_expr);

            expr_right = GM_NULL;   // 右边表达式置空
        }
        else
        {
            break;
        }

    }

    return expr;
}

// 解析if语句，未完善
GM_LOCAL astnode* parse_if_stmt(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ast_if_stmt_node *if_stmt = GM_NULL;
    astnode *if_astnode = GM_NULL;


    return if_astnode;
}

// 解析for语句，未完善
GM_LOCAL astnode* parse_for_stmt(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *for_astnode = GM_NULL;


    return for_astnode;
}

// 解析while语句，未完善
GM_LOCAL astnode* parse_while_stmt(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *while_astnode = GM_NULL;


    return while_astnode;
}

// 解析return语句
GM_LOCAL astnode* parse_return_stmt(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t is_expect = expect_token(TOKEN_RETURN);
    if(!is_expect)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect 'return', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    astnode* expr_astnode = parse_expression(parser);
    if(!expr_astnode)
    {
        GM_DEBUG(PARSER_TAG, "parse_expression fail\n");
        return GM_NULL;
    }

    is_expect = expect_token(TOKEN_SEMICOLON);
    if(!is_expect)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a ',', but token is '%s'\n",
            get_cur_token()->text);
        return GM_NULL;
    }

    ast_return_stmt_node *return_stmt = create_ast_return_stmt_node(parser->tree,
        expr_astnode);

    astnode *return_stmt_astnode = create_wrap_astnode(parser->tree,
        ASTNODE_RETURN_STMT, return_stmt);

    return return_stmt_astnode;
}

// 解析最后的结束语句，未完善
GM_LOCAL astnode* parse_stmt_eof(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *n = GM_NULL;


    return n;
}

// 解析typedef语句，未完善
GM_LOCAL astnode* parse_typedef_stmt(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *n = GM_NULL;


    return n;
}

// 类类型定义struct等解析
GM_LOCAL astnode* parse_type_declaration(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    astnode *n = GM_NULL;


    return n;
}

// 解析变量声明，需完善变量类型的大小识别
GM_LOCAL astnode* parse_var_declaration(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    // 类型
    token_t name_token = {0};
    gm_bool_t is_success = GM_FALSE;
    ast_type_node *var_type = parse_type_specifier_and_declarator(
        parser, &name_token, &is_success);
    if((!is_success) || (!var_type))
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier_and_declarator fail\n");
        return GM_NULL;
    }

    // 检查是否重定义
    if(check_is_redefinition(parser->table->current, name_token.text))
    {
        GM_DEBUG(PARSER_TAG, "var \"%s\" redefinition\n", name_token.text);
        return GM_NULL;
    }

    // 函数名
    ast_identifier_node *var_name = create_ast_identifier_node(
        parser->tree, name_token.text);

    astnode* init_value = GM_NULL;
    token_t *t = get_cur_token();
    if(t->type == TOKEN_ASSIGN)
    {
        get_next_token();
        init_value = parse_expression(parser);
        if(!init_value)
        {
            GM_DEBUG(PARSER_TAG, "parse_expression fail\n");
            return GM_NULL;
        }
    }
    is_success = expect_token(TOKEN_SEMICOLON);
    if(!is_success)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a ';', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    ast_var_decl_node *var = create_ast_var_decl_node(parser->tree,
        var_type, var_name, init_value);
    astnode *var_astnode = create_wrap_astnode(parser->tree,
        ASTNODE_VARIABLE_DECL, var);

    // 收集该变量
    symbol_table_collect_symbol(parser->table, var_name->name,
        SYMBOL_TMP_VAR, var, var_type->type_size);

    return var_astnode;
}

// 解析函数参数列表，需完善参数类型的大小识别
GM_LOCAL astnode* parse_func_param_list(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    token_t *t = GM_NULL;
    token_t name_token = {0};
    gm_bool_t is_success = GM_FALSE;
    astnode *var_astnode = GM_NULL;
    ast_var_decl_node *var = GM_NULL;
    ast_type_node *var_type = GM_NULL;
    ast_identifier_node *var_name = GM_NULL;
    astnode *params = create_param_list_node(parser->tree);

    while(1)
    {
        var_type = parse_type_specifier_and_declarator(parser, &name_token, &is_success);
        if(!is_success)
        {
            break;
        }

        // 检查是否重定义
        if(check_is_redefinition(parser->table->current, name_token.text))
        {
            GM_DEBUG(PARSER_TAG, "var \"%s\" redefinition\n", name_token.text);
            return GM_NULL;
        }

        var_name = create_ast_identifier_node(parser->tree, name_token.text);
        var = create_ast_var_decl_node(parser->tree, var_type, var_name, GM_NULL);

        var_astnode = create_wrap_astnode(parser->tree, ASTNODE_VARIABLE_DECL, var);
        container_add_child(params, var_astnode);

        // 收集该变量
        symbol_table_collect_symbol(parser->table,
            var_name->name, SYMBOL_FUNC_ARG_VAR, var, var_type->type_size);

        // 右括号退出
        t = get_cur_token();
        if(t->type == TOKEN_RBRACKET)
        {
            is_success = GM_TRUE;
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

    if(!is_success)
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier_and_declarator fail\n");
    }

    return params;
}

// 通过块语句的类型解析对应的语句
GM_LOCAL astnode* parse_stmt_by_type(parser_t *parser, token_t *t)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == t, GM_NULL);

    astnode *stmt_astnode = GM_NULL;
    gm_bool_t is_expect = GM_FALSE;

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
            is_expect = expect_token(TOKEN_SEMICOLON);
            if(!is_expect)
            {
                GM_DEBUG(PARSER_TAG, "Error: expect a ',', but token is '%s'\n", get_cur_token()->text);
                return GM_NULL;
            }
            break;
    }

    return stmt_astnode;
}

// 解析块语句
GM_LOCAL astnode* parse_block_stmt(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    token_t *t = GM_NULL;
    astnode *stmt_astnode = GM_NULL;
    astnode *body = create_block_stmt_node(parser->tree);

    while(1)
    {
        t = get_cur_token();
        if(!t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_NULL;
        }

        if(t->type == TOKEN_RBRACE)
        {
            break;
        }

        stmt_astnode = parse_stmt_by_type(parser, t);
        if(!stmt_astnode)
        {
            GM_DEBUG(PARSER_TAG, "parse fail\n");
            return GM_NULL;
        }

        container_add_child(body, stmt_astnode);
    }

    return body;
}

// 解析函数声明或者调用
GM_LOCAL astnode* parse_func_declare_or_def(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    // 返回值类型
    token_t name_token = {0};
    gm_bool_t is_expect = GM_FALSE;
    ast_type_node *return_type = parse_type_specifier_and_declarator(
        parser, &name_token, &is_expect);
    if((!is_expect) || (!return_type))
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier_and_declarator fail\n");
        return GM_NULL;
    }

    // TODO：可增加函数名查重检查，注意函数重载
    // 检查是否重定义
    if(check_is_redefinition(parser->table->current, name_token.text))
    {
        GM_DEBUG(PARSER_TAG, "var \"%s\" redefinition\n", name_token.text);
        return GM_NULL;
    }

    // 函数名
    ast_identifier_node *func_name = create_ast_identifier_node(
        parser->tree, name_token.text);

    is_expect = expect_token(TOKEN_LBRACKET);
    if(!is_expect)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a '(', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    scope *current_scope = parser->table->current;
    scope *new_scope = enter_new_scope(current_scope, func_name->name);

    // 解析函数参数
    astnode *params = parse_func_param_list(parser);
    if(!params)
    {
        GM_DEBUG(PARSER_TAG, "parse_func_param_list fail\n");
        return GM_NULL;
    }

    is_expect = expect_token(TOKEN_RBRACKET);
    if(!is_expect)
    {
        GM_DEBUG(PARSER_TAG, "Error: expect a ')', but token is '%s'\n", get_cur_token()->text);
        return GM_NULL;
    }

    astnode *body = GM_NULL;
    token_t *t = get_cur_token();
    if(!t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
    }
    if(t->type == TOKEN_SEMICOLON)
    {
        // 函数声明
        // child = create_astnode(parser->tree, );
    }
    else if(t->type == TOKEN_LBRACE)
    {
        get_next_token();

        // 函数定义,块语句解析
        body = parse_block_stmt(parser);
        if(!body)
        {
            return GM_NULL;
        }

        is_expect = expect_token(TOKEN_RBRACE);
        if(!is_expect)
        {
            GM_DEBUG(PARSER_TAG, "Error: expect a '}', but token is '%s'\n", get_cur_token()->text);
            return GM_NULL;
        }
    }

    exit_current_scope(new_scope);
    parser->table->current = current_scope;

    ast_func_decl_node *func = create_ast_func_decl_node(parser->tree,
        return_type, func_name, params, body, new_scope);
    astnode *func_astnode = create_wrap_astnode(parser->tree,
        ASTNODE_FUNCTION_DECL, func);

    // 收集函数名，可拓展函数重载
    symbol_table_collect_symbol(parser->table, func_name->name,
         SYMBOL_FUNC, func, return_type->type_size);

    return func_astnode;
}

// 识别全局语句类型
GM_LOCAL GlobalStmtType indentify_global_stmt_type(parser_t* parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    token_t *cur = get_cur_token();
    if(!cur)
    {
        GM_DEBUG(PARSER_TAG, "get_next_token fail\n");
        return STMT_UNKNOWN;
    }

    switch(cur->type)
    {
        case TOKEN_EOF:
            return STMT_EOF;
    
        case TOKEN_TYPEDEF:
            return STMT_TYPEDEF;

        case TOKEN_STRUCT:
        case TOKEN_ENUM:
            return STMT_TYPE_DEF;

        default:
            break;
    }

    // 保存当前token;
    token_t *tmp = cur;
    gm_bool_t is_success = try_parse_type_specifier(parser);
    if(!is_success)
    {
        return STMT_UNKNOWN;
    }

    Declarator d = {0};
    is_success = try_parse_declarator(parser, &d);
    if(!is_success)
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

// 解析全局语句
GM_LOCAL astnode *parse_global_stmt_type(parser_t* parser, GlobalStmtType type)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_NULL);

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

// 简单打印结果
GM_LOCAL gm_bool_t parser_print(parser_t *parser)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == parser, GM_FALSE);
    GM_DEBUG(PARSER_TAG, "stmt_num is %d\n", parser->stmt_num);

    return GM_TRUE;
}

// 创建语法分析上下文
GM_PUBLIC parser_t* parser_create(gm_char_t *file_name)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == file_name, GM_NULL);

    parser_t *parser = (parser_t*)GM_MALLOC(sizeof(parser_t));
    if(!parser)
    {
        GM_DEBUG(PARSER_TAG, "parser GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)parser, 0, sizeof(parser_t));

    parser->tree = ast_create();
    parser->table = symbol_table_init(file_name , REGION_SIZE);

    return parser;
}

// 销毁语法分析上下文
GM_PUBLIC gm_bool_t parser_destroy(parser_t *parser)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == parser, GM_FALSE);

    if(parser->tree) ast_destroy(parser->tree);
    if(parser->table) symbol_table_destroy(parser->table);
    GM_FREE(parser);

    return GM_TRUE;
}

// 执行语法分析
GM_PUBLIC gm_bool_t parser_analysis(parser_t *parser)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == parser, GM_FALSE);
    GM_DEBUG(PARSER_TAG, "start\n");

    parser->tree->root = create_program_node(parser->tree);

    astnode *n = GM_NULL;
    GlobalStmtType cur_type = STMT_UNKNOWN;
    for( ; ; )
    {
        cur_type = indentify_global_stmt_type(parser);
        if(cur_type == STMT_UNKNOWN)
        {
            GM_DEBUG(PARSER_TAG, "indentify_global_stmt_type fail\n");
            break;
        }

        n = parse_global_stmt_type(parser, cur_type);
        if(!n)
        {
            break;
        }

        parser->stmt_num++;
        container_add_child(parser->tree->root, n);
    }
    if(cur_type == STMT_UNKNOWN)
    {
        GM_DEBUG(PARSER_TAG, "ast tree build fail!\n\n");
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "ast tree build success!\n\n");
        parser_print(parser);
    }

    GM_DEBUG(PARSER_TAG, "finish\n");
    return GM_TRUE;
}

