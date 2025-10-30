#ifndef __LEXER_H__
#define __LEXER_H__


#include "DropLang.h"
#include "gm_region.h"
#include "gm_string.h"

#define LEXER_TAG         "lexer"

#define TOKEN_GEN_NUM           10
#define TOKEN_KEYWORD_START     10



typedef enum {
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

}LEXER_TOKEN;


// token
typedef struct token
{
    gm_char_t *file_name;       // 
    gm_size_t line;             // 
    gm_size_t column;           // 

    LEXER_TOKEN type;

    union token_data
    {
        gm_char_t   char_data;
        gm_char_t*  string_data;
        gm_int32_t  int_data;
        gm_double_t double_data;
    } data;

    gm_char_t *text;            // 
    gm_size_t text_len;         // 

    struct token *next;

} Token;


typedef struct token_stream
{
    Token *token_head;
    Token *token_current;
    Token *token_tail;
    gm_region_t *token_pool;
    gm_string_table_t *string_pool;


    gm_size_t token_count;

} TokenStream;



// 缓冲区管理结构体
typedef struct
{
    gm_size_t pos;              // 缓冲区开始下标
    gm_size_t used;             // 缓冲区已使用的偏移量
    gm_size_t capacity;         // 缓冲区容量
    gm_char_t *buff;            // 缓冲区指针
}BuffManager;

// 文件管理结构体
typedef struct
{
    gm_bool_t reentry;          // 是否可以继续使用
    gm_bool_t eof_reached;      // 是否到达文件末尾
    gm_size_t offset;           // 文件指针相对于文件头当前位置
    gm_char_t *file_name;       // 文件名

    BuffManager *buff_handle;   // 文件对应的缓冲区管理
}FileManager;


FileManager* FileManager_Create(const gm_char_t *file_name, 
    gm_size_t len, gm_size_t buff_size);

gm_bool_t FileManager_Release(FileManager *pManager);


GM_INLINE gm_bool_t is_num_prefix(gm_char_t ch)
{
    return ch >= '0' && ch <= '9';
}

GM_INLINE gm_bool_t is_identify_prefix(gm_char_t ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch == '_');
}


GM_PUBLIC gm_bool_t lexer_init(gm_void_t);
GM_PUBLIC gm_bool_t lexer_destroy(gm_void_t);
GM_PUBLIC gm_bool_t lexer(FileManager *pManager);

GM_PUBLIC Token* get_cur_token(gm_void_t);
GM_PUBLIC Token* get_next_token(gm_void_t);
GM_PUBLIC gm_bool_t expect_token(LEXER_TOKEN type);
GM_PUBLIC gm_bool_t reset_cur_token(Token *current);
GM_PUBLIC gm_bool_t token_is_base_type(LEXER_TOKEN type);


#endif /* __LEXER_H__ */