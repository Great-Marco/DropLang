/*************************************************************
 * 文件名称: gm_utils.h
 * 文件功能: 定义工具库的公共接口
 * 
 * 【模块概述】
 * 提供各个工具库文件的引用
 * 
 * 【使用说明】
 * 1. 直接使用
 * 
 * 【注意事项】
 * 1. 后续扩展的工具可以在此进行添加
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#ifndef __UTILS_H__
#define __UTILS_H__

#include <DropLang.h>

#define UTILS_TAG       "utils"

// 检查是否为预处理指令前缀
GM_INLINE gm_bool_t check_is_direct_prefix(gm_char_t ch)
{
    return ch == '#';
}

// 检查是否为数字前缀
GM_INLINE gm_bool_t check_is_num_prefix(gm_char_t ch)
{
    return ch >= '0' && ch <= '9';
}

// 检查是否为标识符前缀
GM_INLINE gm_bool_t check_is_identify_prefix(gm_char_t ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch == '_');
}

#endif /* __UTILS_H__ */
