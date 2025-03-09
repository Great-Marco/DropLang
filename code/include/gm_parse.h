
/***********************************************************

 * Copyright (c) 2025, Great Macro, All Rights Reserved.
 * File:        gm_parse.h
 * Date:        2025-02-15
 * Author:      Great Macro
 * Version:     1.0
 * Description: 对词法分析和语法分析所需要的结构体进行声明和定义

 ***********************************************************/


#ifndef __GM_PARSE_H__
#define __GM_PARSE_H__



#include <DropLang.h>
#include <gm_string.h>


/* 关键字种别码 */
enum GM_WORD_KEYWORD
{
    GM_WORD_KEYWORD_MIN,

    /********* 条件语句 *********/
    GM_WORD_KEYWORD_IF,                     // if
    GM_WORD_KEYWORD_ELSE,                   // else

    /********* 循环语句 *********/
    GM_WORD_KEYWORD_FOR,                    // for
    GM_WORD_KEYWORD_WHILE,                  // while
    GM_WORD_KEYWORD_DOWHILE,                // do while

    /********* 类型声明 *********/
    GM_WORD_KEYWORD_INT,                    // int
    GM_WORD_KEYWORD_UINT,                   // uint
    GM_WORD_KEYWORD_CHAR,                   // char
    GM_WORD_KEYWORD_UCHAR,                  // uchar
    GM_WORD_KEYWORD_FLOAT,                  // float
    GM_WORD_KEYWORD_DOUBLE,                 // double
    GM_WORD_KEYWORD_STRUCT,                 // struct

    GM_WORD_KEYWORD_MAX
};
typedef enum GM_WORD_KEYWORD    GM_WORD_KEYWORD_E;


/* 关键字表的存储结构 */
struct gm_keyword
{
    gm_char_t word[20];
    GM_WORD_KEYWORD_E style;
};
typedef struct gm_keyword       gm_keyword_t;
typedef struct gm_keyword*      gm_keyword_p;


/* 运算符种别码 */
enum GM_WORD_OPERATOR
{
    GM_WORD_OPERATOR_MIN,

    /* 其他运算符 */
    // -> 指针运算符

    /********* 位运算符 *********/
    GM_WORD_OPERATOR_OR,                    // |  或
    GM_WORD_OPERATOR_AND,                   // &  与
    GM_WORD_OPERATOR_XOR,                   // ^  异或
    GM_WORD_OPERATOR_REVERSE,               // ~  取反
    GM_WORD_OPERATOR_LEFT_MOVE,             // << 左移
    GM_WORD_OPERATOR_RIGHT_MOVE,            // >> 右移


    /********* 算术运算符 *********/
    GM_WORD_OPERATOR_ADD,                   // +  加法
    GM_WORD_OPERATOR_SUB,                   // -  减法
    GM_WORD_OPERATOR_MUL,                   // *  乘法
    GM_WORD_OPERATOR_DIV,                   // /  除法
    GM_WORD_OPERATOR_MOD,                   // %  取模
    GM_WORD_OPERATOR_HEAD_ADD,              // ++ 前置自增
    GM_WORD_OPERATOR_TAIL_ADD,              // ++ 后置自增
    GM_WORD_OPERATOR_HEAD_SUB,              // -- 前置自减
    GM_WORD_OPERATOR_TAIL_SUB,              // -- 后置自减


    /********* 比较运算符 *********/
    GM_WORD_OPERATOR_EQUAL,                 // == 等于
    GM_WORD_OPERATOR_NOT_EQUAL,             // != 不等于
    GM_WORD_OPERATOR_LESS_EQUAL,            // <= 小于等于
    GM_WORD_OPERATOR_GREAT_EQUAL,           // >= 大于等于


    /********* 逻辑运算符 *********/
    GM_WORD_OPERATOR_LOGIC_OR,              // |  逻辑或
    GM_WORD_OPERATOR_LOGIC_AND,             // &  逻辑与
    GM_WORD_OPERATOR_LOGIC_NOT,             // !  逻辑非
    GM_WORD_OPERATOR_LOGIC_OR_OR,           // || 短路或
    GM_WORD_OPERATOR_LOGIC_AND_AND          // && 短路与
    

    /********* 赋值运算符 *********/
    GM_WORD_OPERATOR_ASSIGN,                // =  赋值
    GM_WORD_OPERATOR_ADD_ASSIGN,            // += 赋值
    GM_WORD_OPERATOR_SUB_ASSIGN,            // -= 赋值
    GM_WORD_OPERATOR_MUL_ASSIGN,            // *= 赋值
    GM_WORD_OPERATOR_DIV_ASSIGN,            // /= 赋值
    GM_WORD_OPERATOR_MOD_ASSIGN,            // %= 赋值
    GM_WORD_OPERATOR_OR_ASSIGN,             // |= 或赋值
    GM_WORD_OPERATOR_AND_ASSIGN,            // &= 与赋值
    GM_WORD_OPERATOR_XOR_ASSIGN,            // ^= 异或赋值
    GM_WORD_OPERATOR_REVERSE_ASSIGN,        // ~= 取反赋值
    GM_WORD_OPERATOR_LEFT_MOVE_ASSIGN,      // <<= 左移赋值
    GM_WORD_OPERATOR_RIGHT_MOVE_ASSIGN,     // >>= 右移赋值

    GM_WORD_OPERATOR_MAX
};
typedef enum GM_WORD_OPERATOR   GM_WORD_OPERATOR_E;

/* 运算符的存储结构 */
struct gm_operator
{
    gm_char_t word[4];
    GM_WORD_OPERATOR_E style;
};
typedef struct gm_operator      gm_operator_t;
typedef struct gm_operator*     gm_operator_p;



/* 分隔符的种别码 */
enum GM_WORD_SEPARTOR
{
    GM_WORD_SEPARTOR_MIN,

    GM_WORD_SEPARTOR_SPACE,             //   空格
    GM_WORD_SEPARTOR_COMMA,             // , 逗号
    GM_WORD_SEPARTOR_SEMICOLON,         // ; 分号

    GM_WORD_SEPARTOR_BACKSLASH,         // \ 反斜杠

    GM_WORD_SEPARTOR_SINGLE_QUOTE,      // ' 单引号
    GM_WORD_SEPARTOR_DOUBLE_QUOTE,      // " 双引号

    GM_WORD_SEPARTOR_OPEN_CURLY,        // { 左花括号
    GM_WORD_SEPARTOR_CLOSE_CURLY,       // } 右花括号

    GM_WORD_SEPARTOR_OPEN_PAREN,        // ( 左圆栝号
    GM_WORD_SEPARTOR_CLOSE_PAREN,       // ) 右圆栝号

    GM_WORD_SEPARTOR_OPEN_BRACKET,      // [ 左方括号
    GM_WORD_SEPARTOR_CLOSE_BRACKET,     // ] 右方括号

    GM_WORD_SEPARTOR_MAX
};
typedef enum GM_WORD_SEPARTOR          GM_WORD_SEPARTOR_E;

/* 分隔符的存储结构 */
struct gm_seperator
{
    gm_char_t word[2];
    GM_WORD_SEPARTOR_E style;
};
typedef struct gm_seperator         gm_separtor_t;
typedef struct gm_seperator*        gm_separtor_p;




/* 识别的单词类型 */
enum GM_WORD_TYPE
{
    GM_WORD_TYPE_MIN,

    GM_WORD_TYPE_CONST,          // 常量
    GM_wORD_TYPE_LABEL,          // 标识符
    GM_WORD_TYPE_KEYWORD,        // 关键字
    GM_WORD_TYPE_OPERATOR,       // 运算符
    GM_WORD_TYPE_SEPARATOR,      // 分隔符

    GM_WORD_TYPE_MAX
};
typedef enum GM_WORD_TYPE       GM_WORD_TYPE_E;


/* 单词的存储格式 */
struct gm_word
{
    gm_list_t   list;       // 管理所有单词的链表
    GM_WORD_TYPE_E type;    // 单词的类型
    union
    {
        gm_float_t      f;
        gm_double_t     d;
        gm_string_p     s;
        gm_int32_t      i32;
        gm_uint32_t     u32;
    }data;                  // 具体的数据类型

    gm_uint32_t pos;        // 文本的列号
    gm_uint32_t line;       // 文本的行号
    gm_string_p file;       // 源代码的文件名
    gm_string_p text;       // 源代码里的文本
};
typedef struct gm_word          gm_word_t;
typedef struct gm_word*         gm_word_p;



/* 词法分析状态转换表 */
struct gm_word_state_change
{
    gm_char_t   word_y[4];
    gm_char_t   word_x;
    gm_char_t   word_value[4];
};
typedef struct gm_word_state_change gm_word_state_change_t;






#endif /* __GM_PARSE_H__ */