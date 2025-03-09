

#include <gm_parse.h>


// 关键字表
gm_keyword_t ga_keyword[] =
{
    /********* 条件语句 *********/
    {"if",     GM_WORD_KEYWORD_IF},
    {"else",   GM_WORD_KEYWORD_ELSE},
    
    /********* 循环语句 *********/
    {"for",    GM_WORD_KEYWORD_FOR},
    {"while",  GM_WORD_KEYWORD_WHILE},
    {"do",     GM_WORD_KEYWORD_DOWHILE},

    /********* 类型声明 *********/
    {"int",    GM_WORD_KEYWORD_INT},
    {"uint",   GM_WORD_KEYWORD_UINT},
    {"char",   GM_WORD_KEYWORD_CHAR},
    {"uchar",  GM_WORD_KEYWORD_UCHAR},
    {"float",  GM_WORD_KEYWORD_FLOAT},
    {"double", GM_WORD_KEYWORD_DOUBLE},
    {"struct", GM_WORD_KEYWORD_STRUCT}
};

// 运算符表, 顺序打乱，把常用的放在最前面，方便查找
gm_operator_t ga_operator[] = 
{
    {"=",   GM_WORD_OPERATOR_ASSIGN},
    {"==", GM_WORD_OPERATOR_EQUAL},
    {"!=", GM_WORD_OPERATOR_NOT_EQUAL},
    {"<=", GM_WORD_OPERATOR_LESS_EQUAL},
    {">=", GM_WORD_OPERATOR_GREAT_EQUAL},
    {"||", GM_WORD_OPERATOR_LOGIC_OR_OR},
    {"&&", GM_WORD_OPERATOR_LOGIC_AND_AND},
    {"+",  GM_WORD_OPERATOR_ADD},
    {"-",  GM_WORD_OPERATOR_SUB},
    {"*",  GM_WORD_OPERATOR_MUL},
    {"/",  GM_WORD_OPERATOR_DIV},
    {"%",  GM_WORD_OPERATOR_MOD},
    {"!",  GM_WORD_OPERATOR_LOGIC_NOT},
    {"++", GM_WORD_OPERATOR_HEAD_ADD},
    {"++", GM_WORD_OPERATOR_TAIL_ADD},
    {"--", GM_WORD_OPERATOR_HEAD_SUB},
    {"--", GM_WORD_OPERATOR_TAIL_SUB},


    {"|",  GM_WORD_OPERATOR_LOGIC_OR},
    {"&",  GM_WORD_OPERATOR_LOGIC_AND},
    {"|",  GM_WORD_OPERATOR_OR},
    {"&",  GM_WORD_OPERATOR_AND},
    {"^",  GM_WORD_OPERATOR_XOR},
    {"~",  GM_WORD_OPERATOR_REVERSE},
    {"<<", GM_WORD_OPERATOR_LEFT_MOVE},
    {">>", GM_WORD_OPERATOR_RIGHT_MOVE},

    {"+=",  GM_WORD_OPERATOR_ADD_ASSIGN},
    {"-=",  GM_WORD_OPERATOR_SUB_ASSIGN},
    {"*=",  GM_WORD_OPERATOR_MUL_ASSIGN},
    {"/=",  GM_WORD_OPERATOR_DIV_ASSIGN},
    {"%=",  GM_WORD_OPERATOR_MOD_ASSIGN},
    {"|=",  GM_WORD_OPERATOR_OR_ASSIGN},
    {"&=",  GM_WORD_OPERATOR_AND_ASSIGN},
    {"^=",  GM_WORD_OPERATOR_XOR_ASSIGN},
    {"~=",  GM_WORD_OPERATOR_REVERSE_ASSIGN},
    {"<<=", GM_WORD_OPERATOR_LEFT_MOVE_ASSIGN},
    {">>=", GM_WORD_OPERATOR_RIGHT_MOVE_ASSIGN}
};

// 分隔符
gm_separtor_t ga_separtor[] = 
{
    {" ",  GM_WORD_SEPARTOR_SPACE},
    {";",  GM_WORD_SEPARTOR_SEMICOLON},
    {",",  GM_WORD_SEPARTOR_COMMA},
    {"'",  GM_WORD_SEPARTOR_SINGLE_QUOTE},
    {"\"", GM_WORD_SEPARTOR_DOUBLE_QUOTE},
    {"{",  GM_WORD_SEPARTOR_OPEN_CURLY},
    {"}",  GM_WORD_SEPARTOR_CLOSE_CURLY},
    {"(",  GM_WORD_SEPARTOR_OPEN_PAREN},
    {")",  GM_WORD_SEPARTOR_CLOSE_PAREN},
    {"[",  GM_WORD_SEPARTOR_OPEN_BRACKET},
    {"]",  GM_WORD_SEPARTOR_CLOSE_BRACKET}
    {"\\", GM_WORD_SEPARTOR_BACKSLASH},
};

// 词法分析状态转换表
gm_word_state_change_t ga_word_state_change[] = 
{
    /* 常量 */
    { "0", '0', "0"},


    /* 标识符 */
    { "_", 'a', "a"},
    { "a", 'a', "a"},
    { "a", '0', "a"},


    /* 运算符 */
    { "+", '=', "+="},
    { "-", '=', "-="},
    { "*", '=', "*="},
    { "/", '=', "/="},
    { "%", '=', "%="},

    { "|", '=', "|="},
    { "&", '=', "&="},
    { "!", '=', "!="},
    { "^", '=', "^="},

    { "=", '=', "=="},
    { "<", '=', "<="},
    { "<", '<', "<<"},
    { ">", '=', ">="},
    { ">", '>', ">>"},


    /* 分隔符 */
    

};