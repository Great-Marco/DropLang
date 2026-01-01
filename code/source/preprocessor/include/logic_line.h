/*************************************************************
 * 文件名称: logic_line.h
 * 文件功能: 定义逻辑行的公共接口
 * 
 * 【模块概述】
 * 通过从外部解析源程序，处理续行符和注释后，把一行字符存入逻辑行中
 * 逻辑行的结果送给行处理器进行
 * 
 * 【使用说明】
 * 1. 初始化后，赋值写入
 * 
 * 【注意事项】
 * 1. 逻辑行的容量需要动态扩展
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/


#ifndef __LOGIC_LINE_H__
#define __LOGIC_LINE_H__

#include "DropLang.h"

#define LINE_TAG           "LOGIC_LINE"


// 定义逻辑行结构体，已经处理续行符和注释
typedef struct logic_line
{
    gm_char_t *buff;            // 存储空间
    gm_size_t pos;              // 当前使用位置
    gm_size_t size;             // 行的有效大小
    gm_size_t capacity;         // 行的容量
    gm_size_t start;            // 行在源文件中的开始行号
    gm_size_t end;              // 行在源文件中的结束行号
} logic_line_t;


GM_PUBLIC gm_bool_t logic_line_reset(logic_line_t *line);
GM_PUBLIC gm_bool_t logic_line_buff_realloc(logic_line_t *line);
GM_PUBLIC logic_line_t* logic_line_create(gm_size_t capacity);
GM_PUBLIC gm_bool_t logic_line_destroy(logic_line_t *line);

#endif /* __LOGIC_LINE_H__ */
