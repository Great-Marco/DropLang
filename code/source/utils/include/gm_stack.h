/*************************************************************
 * 文件名称: gm_stack.h
 * 文件功能: 定义通用栈的公共接口
 * 
 * 【模块概述】
 * 通过提供通用栈接口，减少外部重复创建栈的工作
 * 
 * 【使用说明】
 * 1. 栈中可以存放任何数据，但通常是同一类
 * 
 * 【注意事项】
 * 1. 性能优化方面直接采用区域分配器，可以考虑优化
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/


#ifndef __GM_STACK_H__
#define __GM_STACK_H__

#include "gm_utils.h"
#include "gm_region.h"

// 通用栈节点
typedef struct stack_node
{
    gm_void_t *data;        // 栈的数据
    struct stack_node *next;
} gm_stack_node_t;

// 通用栈
typedef struct stack
{
    gm_size_t nums;         // 节点数量
    gm_stack_node_t *top;   // 栈顶
    gm_stack_node_t *base;  // 栈底
    gm_region_t *pool;      // 栈的内存池，可考虑用对象池优化
} gm_stack_t;



GM_PUBLIC gm_stack_t* gm_stack_create(gm_size_t size);
GM_PUBLIC gm_bool_t gm_stack_push(gm_stack_t *stack, gm_void_t *data);
GM_PUBLIC gm_void_t* gm_stack_pop(gm_stack_t *stack);
GM_PUBLIC gm_void_t* gm_stack_get_top(gm_stack_t *stack);
GM_PUBLIC gm_bool_t gm_stack_is_empty(gm_stack_t *stack);
GM_PUBLIC gm_bool_t gm_stack_destroy(gm_stack_t *stack);


gm_bool_t gm_debug_stack(gm_void_t);



#endif /* __GM_STACK_H__ */
