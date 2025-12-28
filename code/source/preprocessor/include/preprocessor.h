/*************************************************************
 * 文件名称: preprocessor.h
 * 文件功能: 定义预处理阶段的公共接口
 * 
 * 【模块概述】
 * 通过处理源程序中的注释和续行符，把逻辑行送入行处理器，得到干净的源程序
 * 
 * 【使用说明】
 * 1. 使用ppcs_create() 进行初始化
 * 2. 使用ppcs_start() 开始预处理
 * 3. 使用ppcs_destroy() 销毁上下文
 * 
 * 【注意事项】
 * 1. 上下文的销毁可以在预处理结束后，立马销毁，不需要等其他编译阶段结束
 * 2. 源程序中，一行的字符不应该超过文件缓冲区的大小
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __PREPROCESSOR_H__
#define __PREPROCESSOR_H__

#include "DropLang.h"
#include "gm_file.h"
#include "directive.h"


#define PPCS_TAG        "preprocessor"


// 文件读取缓冲区
typedef struct file_read_buff
{
    FILE *handle;               // 文件句柄
    gm_char_t *name;            // 文件名
    gm_char_t *buff;            // 缓冲区地址
    gm_size_t pos;              // 当前已经处理完的下标
    gm_size_t size;             // 缓冲区有效大小
    gm_size_t capacity;         // 缓冲区容量，可以动态扩展
    gm_bool_t reach_eof;        // 是否到达文件末尾
    gm_bool_t is_open;          // 文件缓冲区是否打开
} file_read_buff_t;


// 定义行的状态
typedef struct line_state
{
    gm_bool_t in_char;          // 是否在处理字符常量
    gm_bool_t in_string;        // 是否在处理字符串
    gm_bool_t in_comment;       // 是否在注释中
    gm_bool_t in_continuation;  // 是否在处理续行
} line_state_t;


// 预处理上下文
typedef struct ppcs_context
{
    gm_char_t *input_name;      // 源文件名
    gm_char_t *output_name;     // 输出结果的文件名

    gm_file_buffer_t *fb_write; // 输出的写缓冲区
    file_read_buff_t *fb_read;  // 输入的读缓冲区

    logic_line_t *line;         // 当前的逻辑行结果
    line_state_t state;         // 读缓冲区的行状态

    line_handler_t *handler;    // 逻辑行的行处理器

} ppcs_context_t;


GM_PUBLIC ppcs_context_t* ppcs_create(gm_char_t *input_name,
    gm_char_t *output_name, gm_size_t size);

GM_PUBLIC gm_bool_t ppcs_start(ppcs_context_t *ppcs);
GM_PUBLIC gm_bool_t ppcs_destroy(ppcs_context_t *ppcs);


#endif /* __PREPROCESSOR_H__ */
