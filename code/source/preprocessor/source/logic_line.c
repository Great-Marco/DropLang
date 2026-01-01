/**********************************************************
 * 文件名称: logic_line.c
 * 文件功能: 逻辑行的具体实现
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 采用realloc动态扩容，缓冲区建议设置大一点
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/


#include "logic_line.h"

// 逻辑行状态重置
GM_PUBLIC gm_bool_t logic_line_reset(logic_line_t *line)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    GM_MEMSET((gm_void_t*)line->buff, 0, line->size+1);

    line->pos = 0;
    line->size = 0;

    return GM_TRUE;
}

// 扩大一倍逻辑行的缓冲区
GM_PUBLIC gm_bool_t logic_line_buff_realloc(logic_line_t *line)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_char_t *buff = GM_NULL;
    line->capacity *= 2;
    buff = (gm_char_t*)GM_REALLOC(line->buff, line->capacity);
    if(GM_NULL == buff)
    {
        GM_DEBUG(LINE_TAG, "buff GM_REALLOC fail\n");
        return GM_FALSE;
    }

    line->buff = buff;
    return GM_TRUE;
}

// 创建逻辑行
GM_PUBLIC logic_line_t* logic_line_create(gm_size_t capacity)
{
    logic_line_t *line = GM_NULL;
    line = (logic_line_t*)GM_MALLOC(sizeof(logic_line_t));
    if(GM_NULL == line)
    {
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)line, 0, sizeof(logic_line_t));

    line->buff = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * capacity);
    if(GM_NULL == line->buff)
    {
        GM_DEBUG(LINE_TAG, "line->buff GM_MALLOC fail\n");
        GM_FREE(line);
        return GM_NULL;
    }

    line->capacity = capacity;

    return line;
}

// 销毁逻辑行
GM_PUBLIC gm_bool_t logic_line_destroy(logic_line_t *line)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    GM_FREE(line->buff);
    GM_FREE(line);

    return GM_TRUE;
}
