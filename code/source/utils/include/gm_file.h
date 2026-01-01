/*************************************************************
 * 文件名称: gm_file.h
 * 文件功能: 定义文件缓冲区的公共接口
 * 
 * 【模块概述】
 * 通过把内容写入文件缓冲区，减少系统调用的次数，提高写入效率
 * 
 * 【使用说明】
 * 1. 创建文件缓冲区后，需要打开，然后才可以操作
 * 2. 操作完后需要销毁文件缓冲区
 * 
 * 【注意事项】
 * 1. 目前只支持写入操作，读操作未实现
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __GM_FILE_H__
#define __GM_FILE_H__

#include "gm_utils.h"

// 文件缓冲区默认大小
#define FILE_BUFF_SIZE              4096

// 文件访问模式，模仿C标准文件库
// 只读，文件不存在就出错，待拓展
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
