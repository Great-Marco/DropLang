/*************************************************************
 * 文件名称: lexer.h
 * 文件功能: 定义词法分析的公共接口
 * 
 * 【模块概述】
 * 通过对预处理后的文件进行词法分析，产生一个个token给语法分析使用
 * 
 * 【使用说明】
 * 1. 使用lexer_init() 初始化
 * 2. 使用lexer_destroy() 销毁
 * 3. 使用get_cur_token() 或者 get_next_token() 驱动
 * 
 * 【注意事项】
 * 1. 部分词法规则未实现，如双目运算符，字符常量
 * 2. 一开始会先产生一定数量的token，用完后会继续产生
 * 3. 通常有语法分析阶段来驱动词法分析的执行
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#ifndef __LEXER_H__
#define __LEXER_H__


#include "DropLang.h"
#include "gm_region.h"
#include "gm_string.h"

#define LEXER_TAG         "lexer"

#define TOKEN_GEN_NUM           10
#define TOKEN_KEYWORD_START     10


// 定义token种类
typedef enum
{
    TOKEN_ERROR = 0,    // 单词识别错误
    TOKEN_UNFINISH,     // 单词未识别完成
    TOKEN_SUCCESS,      // 单词识别成果

    TOKEN_IDENTIFY,     //  标识符

    // 关键字
    // TOKEN_MAIN = ,
    TOKEN_RETURN = TOKEN_KEYWORD_START,
    TOKEN_IF,
    TOKEN_ELSE,

    TOKEN_FOR,
    TOKEN_WHILE,
    TOKEN_BREAK,

    TOKEN_INT,
    TOKEN_CHAR,
    TOKEN_VOID,
    TOKEN_DOUBLE,

    TOKEN_TYPEDEF,      // typedef
    TOKEN_STRUCT,       // struct
    TOKEN_ENUM,         // enum

    TOKEN_CONST,        // const
    TOKEN_STATIC,       // static


    // 常量
    TOKEN_INT_CONST,
    TOKEN_CHAR_CONST,
    TOKEN_FLOAT_CONST,
    TOKEN_DOUBLE_CONST,
    TOKEN_STRING_CONST,

    // 运算符
    TOKEN_ADD,          // +
    TOKEN_SUB,          // -
    TOKEN_ASTERISK,     // *
    TOKEN_DIV,          // /
    TOKEN_ASSIGN,       // =

    // 分隔符
    TOKEN_LBRACKET,     // (
    TOKEN_RBRACKET,     // )
    TOKEN_LPAREN,       // [
    TOKEN_RPAREN,       // ]
    TOKEN_LBRACE,       // {
    TOKEN_RBRACE,       // }

    TOKEN_COMMA,        // ,
    TOKEN_SEMICOLON,    // ;

    TOKEN_EOF           // 结束符

} LEXER_TOKEN_E;


// token
typedef struct token
{
    gm_char_t *file_name;       // 输入的文件名
    gm_size_t line;             // 行号
    gm_size_t column;           // 列号
    LEXER_TOKEN_E type;         // 种类

    union token_data
    {
        gm_char_t   char_data;
        gm_char_t*  string_data;
        gm_int32_t  int_data;
        gm_double_t double_data;
        gm_uint64_t all_data;
    } data;

    gm_char_t *text;            // 原文本
    gm_size_t text_len;         // 文本长度

    struct token *next;
} token_t;

// 定义token 流
typedef struct token_stream
{
    token_t *token_head;        // 第一个token
    token_t *token_current;     // 当前token，通常是未使用的
    token_t *token_tail;        // 当前流中最后一个，可以变大
    gm_region_t *token_pool;    // 内存池
    gm_string_table_t *string_pool; // 字符串驻留表
    gm_size_t token_count;      // token 数量

} token_stream_t;



// 缓冲区管理结构体，与预处理的读缓冲区不同
typedef struct lexer_buff
{
    gm_size_t pos;              // 缓冲区开始下标
    gm_size_t used;             // 缓冲区已使用的偏移量
    gm_size_t capacity;         // 缓冲区容量
    gm_char_t *buff;            // 缓冲区指针
} lexer_buff_t;


// 文件管理结构体
typedef struct lexer_file
{
    FILE *fp;                   // 文件句柄
    gm_char_t *file_name;       // 文件名
    gm_bool_t is_open;          // 文件是否打开
    gm_bool_t reentry;          // 是否可以继续使用
    gm_bool_t eof_reached;      // 是否到达文件末尾
    gm_size_t offset;           // 文件指针相对于文件头当前位置
    lexer_buff_t *handle;       // 文件对应的缓冲区管理

} lexer_file_t;




GM_PUBLIC gm_bool_t lexer_init(gm_char_t *file_name, gm_size_t buff_size);
GM_PUBLIC gm_bool_t lexer_destroy(gm_void_t);

GM_PUBLIC token_t* get_cur_token(gm_void_t);
GM_PUBLIC token_t* get_next_token(gm_void_t);
GM_PUBLIC gm_bool_t expect_token(LEXER_TOKEN_E type);
GM_PUBLIC gm_bool_t reset_cur_token(token_t *current);
GM_PUBLIC gm_bool_t token_is_base_type(LEXER_TOKEN_E type);


#endif /* __LEXER_H__ */
