

#include "parser.h"



#if 0
typedef enum
{
    TOKEN_INT = 0,
    TOKEN_CHAR,
    TOKEN_DOUBLE,
    TOKEN_VOID,

    TOKEN_INT_CONST,    // int常量
    TOKEN_CHAR_CONST,   // char常量
    TOKEN_DOUBLE_CONST, // double常量

    TOKEN_CONST,        // const
    TOKEN_STATIC,       // static

    TOKEN_TYPEDEF,      // typedef
    TOKEN_STRUCT,       // struct
    TOKEN_ENUM,         // enum

    TOKEN_IF,           // if

    TOKEN_IDENTIFY,     // 标识符

    TOKEN_ADD,          // +
    TOKEN_SUB,          // -

    TOKEN_ASSIGN,       // 等号 =
    TOKEN_ASTERISK,     // 星号 *
    TOKEN_LBRACKET,     // 左括号(
    TOKEN_RBRACKET,     // 右括号)
    TOKEN_LPAREN,       // 左中括号[
    TOKEN_RPAREN,       // 右中括号]
    TOKEN_LBRACE,       // 左花括号{
    TOKEN_RBRACE,       // 右花括号}

    TOKEN_COMMA,        // 逗号
    TOKEN_SEMICOLON,    // 分号

    TOKEN_EOF           // 结束

} TokenType;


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

typedef struct Declarator {
    gm_char_t* name;            // 声明名称
    // Type* type;            // 完整类型信息
    gm_bool_t isFunction;       // 是否为函数声明符
    gm_bool_t isPointer;
    gm_bool_t isArray;

    int array_dis;
    int pointer_dis;
} Declarator;



typedef struct token
{
    gm_char_t *name;
    gm_size_t len;
    TokenType type;

} Token;


typedef struct parser
{
    Token *lexer;
    gm_size_t lexer_cur_num;
    gm_size_t lexer_total_num;

} Parser;

GM_LOCAL ASTNode* parse_exper(Parser *parser);
GM_LOCAL ASTNode* parse_func_params(Parser *parser);
GM_LOCAL Declarator *parse_declarator(Parser *parser);
GM_LOCAL gm_bool_t parse_type_specifier(Parser *parser);
GM_LOCAL ASTNode* parse_var_declaration(Parser *parser);
GM_LOCAL ASTNode* parse_struct_member(Parser *parser);
GM_LOCAL ASTNode* parse_eunm_member(Parser *parser);
GM_LOCAL ASTNode* parse_type_declaration(Parser *parser);
GM_LOCAL ASTNode* parse_func_declaration(Parser *parser);
GM_LOCAL ASTNode* parse_func_definition(Parser *parser);
GM_LOCAL ASTNode* parse_typedef_stmt(Parser *parser);
GM_LOCAL ASTNode* parse_block_stmt(Parser *parser);
GM_LOCAL ASTNode* parse_if_stmt(Parser *parser);

GM_LOCAL gm_bool_t copy_parser(Parser *dst, Parser *src)
{
    GM_PARAM_CHECK(GM_NULL == dst, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == src, GM_FALSE);

    GM_MEMCPY(dst, src, sizeof(Parser));
    return GM_TRUE;
}


GM_LOCAL Declarator* create_declartor(gm_void_t)
{
    Declarator *p = GM_NULL;
    p = (Declarator*)GM_MALLOC(sizeof(Declarator));
    if(GM_NULL == p)
    {
        GM_DEBUG(PARSER_TAG, "p GM_MALLOC\n");
        return GM_NULL;
    }

    GM_MEMSET(p, 0, sizeof(Declarator));
}


GM_LOCAL Token* create_token(gm_char_t *name, gm_size_t len, TokenType type)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);

    Token *n = GM_NULL;
    n = (Token*)GM_MALLOC(sizeof(Token));
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "n GM_MALLOC fail\n");
        return GM_NULL;
    }

    n->name = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) *(len+1));
    if(GM_NULL == n->name)
    {
        GM_DEBUG(PARSER_TAG, "n->name GM_MALLOC fail\n");
        GM_FREE(n);
        return GM_NULL;
    }

    GM_MEMCPY(n->name, name, len);
    n->name[len] = '\0';

    n->len = len;
    n->type = type;

    return n;
}


// 消费一个token
GM_LOCAL gm_bool_t consume_token(Parser *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    if(p->lexer_cur_num + 1 < p->lexer_total_num)
    {
        p->lexer_cur_num++;
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 获取当前token
GM_LOCAL Token* get_cur_token(Parser *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_NULL);

    Token *t = GM_NULL;
    if(p->lexer_cur_num < p->lexer_total_num)
    {
        t = &(p->lexer[p->lexer_cur_num]);
    }

    return t;
}


// 获取下一个token
GM_LOCAL Token* get_next_token(Parser *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_NULL);

    Token *t = GM_NULL;
    if(p->lexer_cur_num + 1 < p->lexer_total_num)
    {
        t = &(p->lexer[p->lexer_cur_num + 1]);
    }

    return t;
}


GM_LOCAL ASTNode* create_astnode(gm_void_t)
{
    ASTNode *n = GM_NULL;
    n = (ASTNode*)GM_MALLOC(sizeof(ASTNode));
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "n GM_MALLOC fail\n");
        return GM_NULL;
    }

    return n;
}

// 是否为基础类型
GM_LOCAL gm_bool_t token_is_base_type(TokenType type)
{
    if(TOKEN_INT <= type && type <= TOKEN_DOUBLE)
    {
        return GM_TRUE;
    }

    return GM_FALSE;
}


// 解析函数参数表
GM_LOCAL ASTNode* parse_func_params(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    Declarator *d = GM_NULL;
    ASTNode*n = GM_NULL;
    Token *t = GM_NULL;
    int member_count = 0;

    // 特殊处理
    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_VOID)
    {
        consume_token(parser);
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_RBRACKET)
        {
            n = create_astnode();
            return n;
        }
        else
        {
            GM_DEBUG(PARSER_TAG, "expect a \")\", but token is %s\n", t->name);
            return GM_NULL;
        }
    }
    else if(t->type == TOKEN_RBRACKET)
    {
        n = create_astnode();
        return n;
    }

    for(member_count = 0 ; 1;)
    {
        status = parse_type_specifier(parser);
        if(GM_FALSE == status)
        {
            //GM_DEBUG(PARSER_TAG, "\n");
            return GM_NULL;
        }

        d = parse_declarator(parser);
        if(GM_NULL == d)
        {
            //GM_DEBUG(PARSER_TAG, "\n");
            return GM_NULL;
        }

        // 逗号或者)
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_COMMA)
        {
            consume_token(parser);
            member_count++;
        }
        else if(t->type == TOKEN_RBRACKET)
        {
            member_count++;
            break;
        }
        else
        {
            return GM_NULL;
        }
    }
    if(member_count)
    {
        n = create_astnode();
    }

    return n;
}


// 类型说明符解析,比如 const static 这些
GM_LOCAL gm_bool_t parse_type_specifier(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, 0);
    Token *t = GM_NULL;
    gm_bool_t status = GM_FALSE;
    gm_bool_t is_base_type;
    gm_bool_t is_user_type;

    // 解析类型限定符, 可能没有
    for( ; ; )
    {
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }

        if(t->type == TOKEN_CONST)
        {
            consume_token(parser);
            // GM_DEBUG(PARSER_TAG, "get token: const\n");
        }
        else if(t->type == TOKEN_STATIC)
        {
            consume_token(parser);
            // GM_DEBUG(PARSER_TAG, "get token: static\n");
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
        consume_token(parser);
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
            GM_DEBUG(PARSER_TAG, "unknow type name : %s\n", t->name);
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
GM_LOCAL Declarator *parse_declarator(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    Token *t = GM_NULL;
    char *name = GM_NULL;
    gm_bool_t is_array = GM_FALSE;
    gm_bool_t is_pointer = GM_FALSE;
    gm_bool_t is_function = GM_FALSE;
    int array_dis = 0;
    int pointer_dis = 0;
    Declarator *d = GM_NULL;
    ASTNode *n = GM_NULL;

    // 1、解析前缀，尝试解析指针，可能没有
    for( ; ;)
    {
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        // 指针类型
        if(t->type == TOKEN_ASTERISK)
        {
            is_pointer = GM_TRUE;
            pointer_dis++;
            consume_token(parser);
        }
        else
        {
            break;
        }
    }

    // 2、解析标识符，必须要有
    if(t->type == TOKEN_IDENTIFY)
    {
        name = t->name;
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a identify, but token is %s \n", t->name);
        return GM_NULL;
    }

    // 3、解析后缀，尝试解析函数，数组，可能没有
    for(;;)
    {
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }

        // 数组[]
        if(is_function == GM_FALSE && t->type == TOKEN_LPAREN)
        {
            consume_token(parser);
            // 解析表达式
            n = parse_exper(parser);
            if (GM_NULL == n)
            {
                GM_DEBUG(PARSER_TAG, "\n");
                return GM_NULL;
            }

            // 解析右中括号
            t = get_cur_token(parser);
            if(GM_NULL == t)
            {
                GM_DEBUG(PARSER_TAG, "no token\n");
                return GM_NULL;
            }
            consume_token(parser);
            if(t->type != TOKEN_RPAREN)
            {
                GM_DEBUG(PARSER_TAG, "expect a \"]\", but token is %s\n", t->name);
                return GM_NULL;
            }
            is_array = GM_TRUE;
            array_dis++;
        }
        // 函数声明
        else if(is_array == GM_FALSE && t->type == TOKEN_LBRACKET)
        {
            consume_token(parser);
            // 解析函数参数
            n = parse_func_params(parser);
            if(GM_NULL == n)
            {
                GM_DEBUG(PARSER_TAG, "parse func params fail\n");
                return GM_NULL;
            }

            // 解析右括号
            t = get_cur_token(parser);
            if(GM_NULL == t)
            {
                GM_DEBUG(PARSER_TAG, "no token\n");
                return GM_NULL;
            }
            consume_token(parser);
            if(t->type != TOKEN_RBRACKET)
            {
                GM_DEBUG(PARSER_TAG, "expect a \")\", but token is %s\n", t->name);
                return GM_NULL;
            }
            is_function = GM_TRUE;
            break;
        }
        else
        {
            break;
        }
    }

    d = create_declartor();
    d->name = name;
    d->isFunction = is_function;
    d->isPointer = is_pointer;
    d->isArray = is_array;
    d->pointer_dis = pointer_dis;
    d->array_dis = array_dis;

    return d;
}


// 解析变量声明语句
GM_LOCAL ASTNode* parse_var_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    Declarator *d = GM_NULL;
    gm_bool_t status = GM_FALSE;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "is not a type\n");
        return GM_NULL;
    }

    for( ; ; )
    {
        d = parse_declarator(parser);
        if(GM_NULL == d)
        {
            GM_DEBUG(PARSER_TAG, " is not derclarator\n");
            return GM_NULL;
        }

        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }

        // 可能有初始化
        if(t->type == TOKEN_ASSIGN)
        {
            consume_token(parser);
            t = get_cur_token(parser);
            if(GM_NULL == t)
            {
                GM_DEBUG(PARSER_TAG, "no token\n");
                return GM_NULL;
            }
            // 解析初始化
        }

        // 可能有逗号，需要继续分析
        if(t->type == TOKEN_COMMA)
        {
            consume_token(parser);
        }
        else
        {
            break;
        }

    }

    // 获取下一个token, 检查是否为分号
    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    consume_token(parser);

    if(t->type != TOKEN_SEMICOLON)
    {
        GM_DEBUG(PARSER_TAG, "token: %s is not a semicolon\n", t->name);
        return GM_NULL;
    }

    n = create_astnode();

    return n;
}

// 解析struct 类型成员
GM_LOCAL ASTNode* parse_struct_member(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    TokenType type = TOKEN_STRUCT;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;
    Declarator *d = GM_NULL;
    int member_count = 0;
    for(member_count = 0 ; 1 ; member_count++)
    {
        status = parse_type_specifier(parser);
        if(GM_FALSE == status)
        {
            if(member_count == 0)
            {
                GM_DEBUG(PARSER_TAG, "is not a type\n");
            }
            // return GM_NULL;
            break;
        }
    
        d = parse_declarator(parser);
        if(GM_NULL == d)
        {
            GM_DEBUG(PARSER_TAG, " is not derclarator\n");
            return GM_NULL;
        }
        if(d->isFunction)
        {
            GM_DEBUG(PARSER_TAG, "can not declare a function in struct \n");
            return GM_NULL;
        }
        
        // 分号
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_SEMICOLON)
        {
            consume_token(parser);
        }
        else
        {
            GM_DEBUG(PARSER_TAG, "expect a \";\", but token is %s\n", t->name);
            return GM_NULL;
        }
    }


    if(member_count > 0)
    {
        n = create_astnode();
    }

    return n;
}

// 解析eunm 类型成员
GM_LOCAL ASTNode* parse_eunm_member(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    TokenType type = TOKEN_STRUCT;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;
    int member_count = 0;

    for(member_count = 0; 1; member_count++)
    {
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_IDENTIFY)
        {
            consume_token(parser);
        }
        else
        {
            break;
        }

        // 可能有初始化
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_ASSIGN)
        {
            consume_token(parser);
            t = get_cur_token(parser);
            if(GM_NULL == t)
            {
                GM_DEBUG(PARSER_TAG, "no token\n");
                return GM_NULL;
            }
            if(t->type == TOKEN_INT_CONST)
            {
                consume_token(parser);
            }
            else
            {
                GM_DEBUG(PARSER_TAG, "expect a constant value, but token is %s\n", t->name);
                return GM_NULL;
            }
        }

        // 逗号
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_COMMA)
        {
            consume_token(parser);
        }
        else
        {
            if(member_count == 0)
            {
                GM_DEBUG(PARSER_TAG, "expect a \",\", but token is %s\n", t->name);
            }
            else
            {
                break;
            }
        }
    }

    if(member_count)
    {
        n = create_astnode();
    }

    return n;
}

// 解析类类型定义语句
GM_LOCAL ASTNode* parse_type_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    TokenType type = TOKEN_STRUCT;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;

    // 能进来这里，说明就是 struct, union, enum一种
    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    type = t->type;
    consume_token(parser);

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_IDENTIFY)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a identify, but token is %s\n", t->name);
        return GM_NULL;
    }

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }

    if(t->type == TOKEN_LBRACE)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \"{\", but token is %s\n", t->name);
        return GM_NULL;
    }

    // 解析结构体
    if(type == TOKEN_STRUCT)
    {
        n = parse_struct_member(parser);
        if(GM_NULL == n)
        {
            GM_DEBUG(PARSER_TAG, "syntax error\n");
            return GM_NULL;
        }
    }
    // 解析枚举
    else if(type == TOKEN_ENUM)
    {
        n = parse_eunm_member(parser);
        if(GM_NULL == n)
        {
            GM_DEBUG(PARSER_TAG, "syntax error\n");
            return GM_NULL;
        }
    }

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }

    if(t->type == TOKEN_RBRACE)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \"}\", but token is %s\n", t->name);
    }

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }

    if(t->type == TOKEN_SEMICOLON)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \";\", but token is %s\n", t->name);
    }

    n = create_astnode();

    return n;
}

// 解析函数声明语句
GM_LOCAL ASTNode* parse_func_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;
    Declarator *d = GM_NULL;

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "is not a type\n");
        return GM_NULL;
    }

    d = parse_declarator(parser);
    if(GM_NULL == d)
    {
        GM_DEBUG(PARSER_TAG, " is not derclarator\n");
        return GM_NULL;
    }

    // 获取下一个token, 检查是否为分号
    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    consume_token(parser);

    if(t->type != TOKEN_SEMICOLON)
    {
        GM_DEBUG(PARSER_TAG, "token: %s is not a semicolon\n", t->name);
        return GM_NULL;
    }


    n = create_astnode();

    return n;
}


// 解析函数定义语句
GM_LOCAL ASTNode* parse_func_definition(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;
    Declarator *d = GM_NULL;

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "is not a type\n");
        return GM_NULL;
    }

    d = parse_declarator(parser);
    if(GM_NULL == d)
    {
        GM_DEBUG(PARSER_TAG, " is not derclarator\n");
        return GM_NULL;
    }

    // 解析块语句
    n = parse_block_stmt(parser);
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "parse_block_stmt fail\n");
        return GM_NULL;
    }

    n = create_astnode();

    return n;
}

// 解析typedef语句, typedef int myint;
GM_LOCAL ASTNode* parse_typedef_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    gm_bool_t status = GM_FALSE;
    gm_bool_t is_base_type;
    Token *t = GM_NULL;
    Declarator *d = GM_NULL;

    // 能进来这里，说明已经识别出 typedef 关键字了
    consume_token(parser);

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, " is not a type\n");
        return GM_NULL;
    }

    d = parse_declarator(parser);
    if(GM_FALSE == d)
    {
        GM_DEBUG(PARSER_TAG, " is not derclarator\n");
        return GM_NULL;
    }

    // 把标识符添加到全局类型定义表中


    // 获取下一个token, 检查是否为分号
    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    consume_token(parser);

    if(t->type != TOKEN_SEMICOLON)
    {
        GM_DEBUG(PARSER_TAG, "token: %s is not a semicolon\n", t->name);
        return GM_NULL;
    }

    ASTNode*n = create_astnode();

    return n;
}

// 解析未知语句
GM_LOCAL ASTNode *parse_unknown_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    return GM_NULL;
}



// 解析if
ASTNode* parse_if_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;
    Declarator *d = GM_NULL;

    // 能进来说明关键字已经是if
    consume_token(parser);

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_LBRACKET)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \"(\", but token is %s\n", t->name);
        return GM_NULL;
    }

    // 解析表达式
    n = parse_exper(parser);
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "parse_exper fail\n");
        return GM_NULL;
    }

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_RBRACKET)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \")\", but token is %s\n", t->name);
        return GM_NULL;
    }

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_LBRACE)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \"{\", but token is %s\n", t->name);
        return GM_NULL;
    }

    // 解析主体
    n = parse_block_stmt(parser);
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "parse_block_stmt fail\n");
        return GM_NULL;
    }

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_RBRACE)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \"}\", but token is %s\n", t->name);
        return GM_NULL;
    }


    n = create_astnode();

    return n;
}


// 解析块语句, 最复杂的，控制，循环，顺序语句，表达式等
GM_LOCAL ASTNode* parse_block_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    gm_bool_t status = GM_FALSE;
    Token *t = GM_NULL;
    ASTNode *n = GM_NULL;
    Declarator *d = GM_NULL;
    int member_count = 0;

    // 希望是一个 {
    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }
    if(t->type == TOKEN_LBRACE)
    {
        consume_token(parser);
    }
    else
    {
        GM_DEBUG(PARSER_TAG, "expect a \"{\", but token is %s\n", t->name);
        return GM_NULL;
    }

    for(member_count = 0 ; 1; member_count++)
    {
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }

        switch(t->type)
        {
            case TOKEN_INT:
            case TOKEN_CHAR:
            case TOKEN_DOUBLE:
            case TOKEN_CONST:
            case TOKEN_STATIC:
                n = parse_var_declaration(parser);
                if(GM_NULL == n)
                {
                    GM_DEBUG(PARSER_TAG, "parse_var_declaration fail\n");
                    return GM_NULL;
                }
                break;

            case TOKEN_IF:
                n = parse_if_stmt(parser);
                break;
            case TOKEN_INT_CONST:
            case TOKEN_IDENTIFY:
                n = parse_exper(parser);

                t = get_cur_token(parser);
                if(GM_NULL == t)
                {
                    GM_DEBUG(PARSER_TAG, "no token\n");
                    return GM_NULL;
                }
                if(t->type == TOKEN_SEMICOLON)
                {
                    consume_token(parser);
                }
                else
                {
                    GM_DEBUG(PARSER_TAG, "expect a \";\", but token is %s\n", t->name);
                    return GM_NULL;
                }
                break;

            case TOKEN_RBRACE:
                consume_token(parser);
                n = create_astnode();
                return n;
            default:
                return GM_NULL;
        }
    }

    return n;
}

// 表达式文法
// expression → additive_expression ( '+'| '-' additive_expression )?
// additive_expression → NUMBER
//                      | IDENTIFIER
//                      | '(' expression ')'

GM_LOCAL ASTNode* parse_additive_expression(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    ASTNode*n = GM_NULL;
    Token *t = GM_NULL;

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "no token\n");
        return GM_NULL;
    }

    if(t->type == TOKEN_INT_CONST)
    {
        consume_token(parser);
    }
    else if(t->type == TOKEN_IDENTIFY)
    {
        consume_token(parser);
    }
    else if(t->type == TOKEN_LBRACKET)
    {
        consume_token(parser);

        n = parse_exper(parser);
        if(GM_NULL == n)
        {
            // GM_DEBUG(PARSER_TAG, "parse_exper fail\n");
            return n;
        }

        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_RBRACKET)
        {
            consume_token(parser);
        }
        else
        {
            GM_DEBUG(PARSER_TAG, "expect a \")\", but token is %s\n", t->name);
            return GM_NULL;
        }
    }
    else
    {
        return GM_NULL;
    }

    n = create_astnode();
    return n;
}



// 解析表达式，暂时先不支持复杂的
GM_LOCAL ASTNode* parse_exper(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    ASTNode*n = GM_NULL;
    Token *t = GM_NULL;
    int member_count = 0;

    // 目前规定的表达式种类较少1，a, a+b, 1-b, a < b

    n = parse_additive_expression(parser);
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "expect a expression, but token is %s\n", t->name);
        return GM_NULL;
    }

    // 解析 1，a, a+b, 1-b 和括号
    for(member_count = 1; 1; member_count++)
    {
        t = get_cur_token(parser);
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "no token\n");
            return GM_NULL;
        }
        if(t->type == TOKEN_ADD || t->type == TOKEN_SUB)
        {
            consume_token(parser);
            n = parse_additive_expression(parser);
            if(GM_NULL == n)
            {
                GM_DEBUG(PARSER_TAG, "expect a expression, but token is %s\n", t->name);
                return GM_NULL;
            }
        }
        else
        {
            break;
        }
    }

    n = create_astnode();

    return n;
}



/**************************************** START ****************************************/

// 测试初始化
Parser* parser_all_init(gm_void_t)
{
    Parser *p = GM_NULL;

    p = (Parser*)GM_MALLOC(sizeof(Parser));
    if(GM_NULL == p)
    {
        GM_DEBUG(PARSER_TAG, "p GM_MALLOC fail\n");
        return GM_NULL;
    }

    static Token lexer[] = 
    {
        // typedef测试
        {"typedef", 0, TOKEN_TYPEDEF},
        {"int", 0, TOKEN_INT}, 
        {"myint", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},
        {"typedef", 0, TOKEN_TYPEDEF},
        {"const", 0, TOKEN_CONST},
        {"static", 0, TOKEN_STATIC},
        {"char", 0, TOKEN_CHAR},
        {"*", 0, TOKEN_ASTERISK},
        {"*", 0, TOKEN_ASTERISK},
        {"mychar", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},

        // 结构体测试
        {"struct", 0, TOKEN_STRUCT},
        {"test", 0, TOKEN_IDENTIFY},
        {"{", 0, TOKEN_LBRACE},
        {"const", 0, TOKEN_CONST},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},
        {"int", 0, TOKEN_INT},
        {"a", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},
        {"}", 0, TOKEN_RBRACE},
        {";", 0, TOKEN_SEMICOLON},

        // 枚举测试
        {"enum", 0, TOKEN_ENUM},
        {"WEEK", 0, TOKEN_IDENTIFY},
        {"{", 0, TOKEN_LBRACE},

        {"MONDAY", 0, TOKEN_IDENTIFY},
        {",", 0, TOKEN_COMMA},
        {"TUESDAY", 0, TOKEN_IDENTIFY},
        {"=", 0, TOKEN_ASSIGN},
        {"2", 0, TOKEN_INT_CONST},
        {",", 0, TOKEN_COMMA},

        {"}", 0, TOKEN_RBRACE},
        {";", 0, TOKEN_SEMICOLON},

        // 变量声明测试
        {"const", 0, TOKEN_CONST},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {",", 0, TOKEN_COMMA},
        {"b", 0, TOKEN_IDENTIFY},
        {",", 0, TOKEN_COMMA},
        {"*", 0, TOKEN_ASTERISK},
        {"c", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},

        // 数组声明测试
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {"[", 0, TOKEN_LPAREN},
        {"10", 0, TOKEN_INT_CONST},
        {"+", 0, TOKEN_ADD},
        {"(", 0, TOKEN_LBRACKET},
        {"1", 0, TOKEN_INT_CONST},
        {"+", 0, TOKEN_ADD},
        {"b", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"+", 0, TOKEN_ADD},
        {"(", 0, TOKEN_LBRACKET},
        {"(", 0, TOKEN_LBRACKET},
        {"x", 0, TOKEN_IDENTIFY},
        {"-", 0, TOKEN_SUB},
        {"b", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"+", 0, TOKEN_ADD},
        {"1", 0, TOKEN_INT_CONST},
        {"-", 0, TOKEN_SUB},
        {"b", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"]", 0, TOKEN_RPAREN},
        {";", 0, TOKEN_SEMICOLON},

        // 函数声明测试
        {"const", 0, TOKEN_CONST},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"func", 0, TOKEN_IDENTIFY},
        {"(", 0, TOKEN_LBRACKET},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {",", 0, TOKEN_COMMA},

        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {",", 0, TOKEN_COMMA},

        {"double", 0, TOKEN_INT},
        {"b", 0, TOKEN_IDENTIFY},
        {",", 0, TOKEN_COMMA},
        {"const", 0, TOKEN_CONST},
        {"char", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"c", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {";", 0, TOKEN_SEMICOLON},

        // 函数定义测试
        {"const", 0, TOKEN_CONST},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"func", 0, TOKEN_IDENTIFY},
        {"(", 0, TOKEN_LBRACKET},
        {"int", 0, TOKEN_INT},
        {"a", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"{", 0, TOKEN_LBRACE},

        // {"const", 0, TOKEN_CONST},
        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},

        {"a", 0, TOKEN_IDENTIFY},
        {"+", 0, TOKEN_ADD},
        {"b", 0, TOKEN_IDENTIFY},
        {";", 0, TOKEN_SEMICOLON},

        {"int", 0, TOKEN_INT},
        {"*", 0, TOKEN_ASTERISK},
        {"a", 0, TOKEN_IDENTIFY},
        {"[", 0, TOKEN_LPAREN},
        {"10", 0, TOKEN_INT_CONST},
        {"+", 0, TOKEN_ADD},
        {"(", 0, TOKEN_LBRACKET},
        {"1", 0, TOKEN_INT_CONST},
        {"+", 0, TOKEN_ADD},
        {"b", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"+", 0, TOKEN_ADD},
        {"(", 0, TOKEN_LBRACKET},
        {"(", 0, TOKEN_LBRACKET},
        {"x", 0, TOKEN_IDENTIFY},
        {"-", 0, TOKEN_SUB},
        {"b", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"+", 0, TOKEN_ADD},
        {"1", 0, TOKEN_INT_CONST},
        {"-", 0, TOKEN_SUB},
        {"b", 0, TOKEN_IDENTIFY},
        {")", 0, TOKEN_RBRACKET},
        {"]", 0, TOKEN_RPAREN},
        {";", 0, TOKEN_SEMICOLON},

        {"}", 0, TOKEN_RBRACE},

        {"", 0, TOKEN_EOF},
    };

    p->lexer = lexer;
    p->lexer_cur_num = 0;
    p->lexer_total_num = sizeof(lexer) / sizeof(lexer[0]);

    return p;
}


// 识别全局语句类型
GlobalStmtType indentify_global_stmt_type(Parser *parser)
{
    GlobalStmtType type = STMT_UNKNOWN;
    gm_bool_t status = GM_FALSE;
    Declarator *d = GM_NULL;
    Token *t = GM_NULL;

    t = get_cur_token(parser);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "there is no token\n");
        return STMT_UNKNOWN;
    }

    if(t->type == TOKEN_EOF)
    {
        return STMT_EOF;
    }

    // 优先处理typedef
    if(t->type == TOKEN_TYPEDEF)
    {
        return STMT_TYPEDEF;
    }

    // 处理 struct, eunm 类型
    if(t->type == TOKEN_STRUCT || t->type == TOKEN_ENUM)
    {
        return STMT_TYPE_DEF;
    }

    // 剩下 变量声明、函数声明、函数定义和未知类型语句
    Parser tmp = {0};
    copy_parser(&tmp, parser);

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "parse_type_specifier fail\n");
        return STMT_UNKNOWN;
    }

    d = parse_declarator(parser);
    if(GM_NULL == d)
    {
        GM_DEBUG(PARSER_TAG, "\n");

        return STMT_UNKNOWN;
    }

    t = get_cur_token(parser);
    // 函数定义或者声明
    if(d->isFunction)
    {
        if(t->type == TOKEN_LBRACE)
        {
            // 函数定义
            copy_parser(parser, &tmp);
            return STMT_FUNC_DEF;
        }
        else if(t->type == TOKEN_SEMICOLON)
        {
            // 函数声明
            copy_parser(parser, &tmp);
            return STMT_FUNC_DECL;
        }
    }
    else
    {
        if(t->type == TOKEN_ASSIGN || t->type == TOKEN_COMMA || t->type == TOKEN_SEMICOLON)
        {
            copy_parser(parser, &tmp);
            return STMT_VAR_DECL;
        }
    }

    return STMT_UNKNOWN;
}


// 根据类型解析全局语句
ASTNode *parse_global_stmt_type(Parser* parser, GlobalStmtType type)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    ASTNode *n = GM_NULL;
    switch(type)
    {
        case STMT_VAR_DECL:
            n = parse_var_declaration(parser);
            break;

        case STMT_TYPE_DEF:
            n = parse_type_declaration(parser);
            break;

        case STMT_FUNC_DECL:
            n = parse_func_declaration(parser);
            break;

        case STMT_FUNC_DEF:
            n = parse_func_definition(parser);
            break;

        case STMT_TYPEDEF:
            n = parse_typedef_stmt(parser);
            break;
        
        case STMT_UNKNOWN:
            n = GM_NULL;
            break;
    }

    return n;
}



// 主流程解析
gm_int32_t parse_program(gm_void_t)
{
    ASTNode *n = GM_NULL;
    GlobalStmtType cur_type = STMT_UNKNOWN;
    Parser *parser = parser_all_init();
    if(GM_NULL == parser)
    {
        return -1;
    }

    for( ; ;)
    {
        cur_type = indentify_global_stmt_type(parser);
        n = parse_global_stmt_type(parser, cur_type);

        // 错误或者结束
        if(cur_type == STMT_EOF)
        {
            GM_DEBUG(PARSER_TAG, "parser success \n");
            break;
        }
        else if(GM_NULL == n)
        {
            GM_DEBUG(PARSER_TAG, "syntax error \n");
            break;
        }

        // 为语法树插入一个节点
        GM_DEBUG(PARSER_TAG, "success add a astnode\n");

    }
}




/********************** test *********************/


gm_index_t parser_var(gm_char_t **text, gm_index_t* pi)
{
    gm_char_t *p = text[*pi];
    // 分号识别
    if(';' == *p)
    {
        GM_DEBUG(PARSER_TAG, "identify ; end\n");
        return 0;
    }

    // 从text[i]中识别出标识符
    if('_' || ('a' <= *p && *p <= 'z') || ('A' <= *p && *p <= 'Z'))
    {
        GM_DEBUG(PARSER_TAG, "indentify var = %s\n", p);
        ++(*pi);
        return parser_var(text, pi);
    }

    // 逗号识别
    else if(',' == *p)
    {
        ++(*pi);
        GM_DEBUG(PARSER_TAG, "identify ,\n");
        return parser_var(text, pi);
    }

    // 识别出其他东西当成错误
    return -1;
}
#endif

#if 0
typedef enum
{
    STMT_VAR_DECL,      // 变量声明
    STMT_TYPE_DEF,      // 类类型定义 (struct/union/enum)
    STMT_FUNC_DECL_DEF, // 函数声明或者定义
    STMT_FUNC_DECL,     // 函数声明
    STMT_FUNC_DEF,      // 函数定义
    STMT_TYPEDEF,       // typedef语句
    STMT_EOF,           // 文件结束语句

    STMT_UNKNOWN        // 未知类型（错误处理）
} GlobalStmtType;

// ast节点类型
typedef enum
{
    ASTNODE_PROGRAME,           // 主程序，main
    ASTNODE_VAR_DECL,           // 变量声明
    ASTNODE_VAR_DEF,            // 变量定义
    ASTNODE_VAR_REF,            // 变量引用

    ASTNODE_FUNC_DECL,          // 函数声明
    ASTNODE_FUNC_DEF,           // 函数定义
    ASTNODE_FUNC_REF,           // 函数调用

    ASTNODE_ASSIGN,             // 赋值语句


    ASTNODE_TYPE_SPECIFIER,     // 类型说明符
    ASTNODE_IDENTIFY,           // 声明符
    ASTNODE_FUNC_PARAM_LIST,    // 参数列表
    ASTNODE_BLOCK_STMT,         // 块语句

    ASTNODE_INT_CONST,          // int常量
    ASTNODE_CHAR_CONST,         // char常量
    ASTNODE_DOUBLE_CONST,       // double常量

} ASTNodeType;



typedef struct astnode
{
    ASTNodeType node_type;
    struct astnode *parent;
    struct astnode *child;
    gm_size_t child_num;
} ASTNode;

typedef struct func_node
{
    ASTNode *return_type;
    ASTNode *func_name;
    ASTNode *param_list;
    ASTNode *blcok;
} ast_func_node;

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



typedef struct parser
{
    gm_region_t *node_pool;
    gm_size_t stmt_num;
} Parser;

Parser *g_parser = GM_NULL;

GM_LOCAL gm_bool_t parse_type_specifier(Parser *parser);
GM_LOCAL Declarator *parse_declarator(Parser *parser);

Parser* parser_init(gm_void_t)
{
    Parser *p = GM_NULL;
    p = (Parser*)GM_MALLOC(sizeof(Parser));
    if(GM_NULL == p)
    {
        GM_DEBUG(PARSER_TAG, "p GM_MALLOC fail\n");
        return p;
    }

    GM_MEMSET((gm_void_t*)p, 0, sizeof(Parser));

    gm_region_t *r = GM_NULL;
    r = gm_region_create(REGION_SIZE);
    p->node_pool = r;

    return p;
}

gm_bool_t parser_destory(Parser *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_FALSE);
    gm_region_destroy(p->node_pool);

    return GM_TRUE;
}

ASTNode* create_astnode()
{
    ASTNode *n = GM_NULL;
    n = (ASTNode*)gm_region_alloc(g_parser->node_pool, sizeof(ASTNode));
    if(GM_NULL == n)
    {
        GM_DEBUG(PARSER_TAG, "n gm_region_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)n, 0, sizeof(ASTNode));
    return n;
}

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
GM_LOCAL gm_bool_t parse_type_specifier(Parser *parser)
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
            GM_DEBUG(PARSER_TAG, "unknow type name : %s\n", t->text);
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
GM_LOCAL Declarator* parse_declarator(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    Declarator *d = GM_NULL;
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
            return GM_NULL;
        }

        if(t->type == TOKEN_ASTERISK)
        {
            isPointer = GM_TRUE;
            pointer_dis++;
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
        GM_DEBUG(PARSER_TAG, "expect a identify, but token is %s \n", t->text);
        return GM_NULL;
    }

    // 3、解析后缀，尝试解析函数，数组，可能没有
    t = get_cur_token();
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
        return GM_NULL;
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
        d = create_declarator();
        d->name = t->text;
        d->isFunction = isFunction;
        d->isVariable = isVariable;
    }

    return d;
}


ASTNode* parse_stmt_eof(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;


    return n;
}

ASTNode* parse_typedef_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;


    return n;
}

ASTNode* parse_type_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;


    return n;
}

ASTNode* parse_var_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;


    return n;
}


ASTNode* parse_func_declaration(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;


    return n;
}

ASTNode* parse_func_definition(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;


    return n;
}


ASTNode* parse_func_param_list(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;

    return n;
}

ASTNode* parse_block_stmt(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *n = GM_NULL;
    Token *t = GM_NULL;

    for( ; ; )
    {
        t = get_cur_token();
        if(GM_NULL == t)
        {
            GM_DEBUG(PARSER_TAG, "get_cur_token fail\n");
            return GM_NULL;
        }

        switch (t->type)
        {
            case TOKEN_IF:
                break;
            case TOKEN_FOR:
                break;
            case TOKEN_WHILE:
                break;

            break;
        }


    }



    return n;
}

ASTNode* parse_func_declare_or_def(Parser *parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    ASTNode *parent = GM_NULL;
    ASTNode *child = GM_NULL;
    Token *t = GM_NULL;
    gm_bool_t status = GM_FALSE;

    parent = create_astnode;

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        return GM_NULL;
    }

    status = expect_token(TOKEN_IDENTIFY);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "expect a identify, but token is \"%s\"\n", get_cur_token()->text);
        return GM_NULL;
    }

    status = expect_token(TOKEN_LBRACKET);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PARSER_TAG, "expect a \"(\", but token is \"%s\"\n", get_cur_token()->text);
        return GM_NULL;
    }

    // 解析函数参数
    child = parse_func_param_list(parser);
    if(GM_NULL == child)
    {
        return GM_NULL;
    }

    t = expect_token(TOKEN_RBRACKET);
    if(GM_NULL == t)
    {
        GM_DEBUG(PARSER_TAG, "expect a \")\", but token is \"%s\"\n", get_cur_token()->text);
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
        child = create_astnode();
    }
    else if(t->type == TOKEN_LBRACE)
    {
        get_next_token();

        // 函数定义,块语句解析
        child = parse_block_stmt(parser);
        if(GM_NULL == child)
        {
            return GM_NULL;
        }

        status = expect_token(TOKEN_RBRACE);
        if(GM_FALSE == status)
        {
            GM_DEBUG(PARSER_TAG, "expect a \"}\", but token is \"%s\"\n", get_cur_token()->text);
            return GM_NULL;
        }

    }

    return parent;
}


GlobalStmtType indentify_global_stmt_type(Parser* parser)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);
    GlobalStmtType type = STMT_UNKNOWN;
    Token *cur = GM_NULL;
    Token *tmp = GM_NULL;
    gm_bool_t status = GM_FALSE;
    Declarator *d = GM_NULL;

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

    status = parse_type_specifier(parser);
    if(GM_FALSE == status)
    {
        return STMT_UNKNOWN;
    }

    d = parse_declarator(parser);
    if(GM_NULL == d)
    {
        return STMT_UNKNOWN;
    }

    if(d->isFunction)
    {
        reset_cur_token(tmp);
        return STMT_FUNC_DECL_DEF;
    }
    else if(d->isVariable)
    {
        reset_cur_token(tmp);
        return STMT_VAR_DECL;
    }

    return STMT_UNKNOWN;
}

ASTNode *parse_global_stmt_type(Parser* parser, GlobalStmtType type)
{
    GM_PARAM_CHECK(GM_NULL == parser, GM_NULL);

    ASTNode *n = GM_NULL;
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

    GM_DEBUG(PARSER_TAG, "parser total stmt num = %d\n", parser->stmt_num);
}

gm_int32_t parse_program(gm_void_t)
{
    ASTNode *n = GM_NULL;
    lexer_init();
    g_parser = parser_init();

    GlobalStmtType cur_type = STMT_UNKNOWN;

    for( ; ; )
    {
        cur_type = indentify_global_stmt_type(g_parser);
        n = parse_global_stmt_type(g_parser, cur_type);
        if(GM_NULL == n)
        {
            break;
        }
        g_parser->stmt_num++;
        GM_DEBUG(PARSER_TAG, "create astnode\n");
    }

    parser_print(g_parser);

    parser_destory(g_parser);
    lexer_destroy();
}



#endif
/********************** test *********************/

Parser* g_parser = GM_NULL;

Parser* parser_init(gm_void_t)
{
    Parser *p = GM_NULL;
    p = (Parser*)GM_MALLOC(sizeof(Parser));
    if(GM_NULL == p)
    {
        GM_DEBUG(PARSER_TAG, "p GM_MALLOC fail\n");
        return p;
    }

    GM_MEMSET((gm_void_t*)p, 0, sizeof(Parser));

    gm_region_t *r = GM_NULL;
    r = gm_region_create(REGION_SIZE);
    p->node_pool = r;

    return p;
}

gm_bool_t parser_destory(Parser *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_FALSE);
    gm_region_destroy(p->node_pool);

    return GM_TRUE;
}

gm_void_t* parser_alloc(gm_size_t size)
{
    return gm_region_alloc(g_parser->node_pool, size);
}


int parser(void)
{
    GM_DEBUG(PARSER_TAG, "start\n");

    // parse_program();

    g_parser = parser_init();

    ast_builder();

    parser_destory(g_parser);

    GM_DEBUG(PARSER_TAG, "finish\n");
    return 1;
}

