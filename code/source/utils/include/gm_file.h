#ifndef __GM_FILE_H__
#define __GM_FILE_H__

#include "gm_utils.h"

#define FILE_BUFF_SIZE              1024

// 文件访问模式，模仿C标准文件库
// 只读，文件不存在就出错
#define FILE_READ_ONLY      "r"

// 只写，文件不存在则创建，存在则覆盖
#define FILE_WRITE_ONLY     "w"


// 文件缓冲区结构
typedef struct file_buffer
{
    gm_char_t *buffer;      // 缓冲区
    gm_size_t capacity;     // 缓冲区容量
    gm_size_t position;     // 当前写入位置

    gm_char_t *file_name;   // 文件名
    FILE *file_handle;      // 操作的文件句柄
    gm_char_t *file_mode;   // 文件访问模式
    gm_bool_t is_open;      // 文件是否打开
    gm_bool_t is_eof;       // 文件读到末尾

} gm_file_buffer_t;



GM_PUBLIC gm_file_buffer_t* gm_file_buffer_create(
    gm_char_t *file_name, gm_char_t *file_mode, gm_size_t buff_size);

GM_PUBLIC gm_bool_t gm_file_buffer_destroy(gm_file_buffer_t *fb);

GM_PUBLIC gm_bool_t gm_file_buffer_open(gm_file_buffer_t *fb);
GM_PUBLIC gm_bool_t gm_file_buffer_close(gm_file_buffer_t *fb);

GM_PUBLIC gm_bool_t gm_file_buffer_fflush(gm_file_buffer_t *fb);

GM_PUBLIC gm_bool_t gm_file_buffer_write(gm_file_buffer_t *fb,
    GM_CONST gm_char_t *format, ...);

GM_PUBLIC gm_bool_t gm_file_buffer_write_string(
    gm_file_buffer_t *fb, GM_CONST gm_char_t *string, gm_size_t len);

#endif /* __GM_FILE_H__ */
