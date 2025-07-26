#ifndef __LEXER_H__
#define __LEXER_H__


#include "DropLang.h"

#define LEXER_TAG         "lexer"

typedef enum{
    TOKEN_ERROR = 0,
    TOKEN_CONTINUE,
    TOKEN_SUCCESS,

    TOKEN_IF,
    TOKEN_ELSE,

    TOKEN_FOR,
    TOKEN_WHILE,
    TOKEN_BREAK,

    TOKEN_INT,
    TOKEN_RETURN

}LEXER_TOKEN;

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

gm_bool_t FileManager_Destroy(FileManager *pManager);


GM_PUBLIC gm_bool_t lexer(FileManager *pManager);

#endif /* __LEXER_H__ */