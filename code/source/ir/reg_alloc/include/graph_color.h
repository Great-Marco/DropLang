/*************************************************************
 * 文件名称: graph_color.h
 * 文件功能: 定义图的着色算法的公共接口
 * 
 * 【模块概述】
 * 为虚拟寄存器分配提供主流程算法
 * 
 * 【使用说明】
 * 1. 使用graph_color_create() 初始化
 * 2. 使用graph_color_run() 执行图的着色算法
 * 3. 使用graph_color_destroy() 销毁
 * 
 * 【注意事项】
 * 1. 栈帧的布局空间未实现，对应参数变量和溢出的空间处理
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __GRAPH_COLOR_H__
#define __GRAPH_COLOR_H__


#include "ir_gen.h"
#include "gm_stack.h"

#define GRAPH_TAG               "graph_color"

// 简化栈的大小
#define SIMPLIFY_STACK_SIZE     1024

typedef struct graph_edge_t graph_edge_t;
typedef struct graph_node_t graph_node_t;


// 溢出节点
typedef struct spill_node_t
{
    gm_char_t *name;            // 变量名
    gm_size_t var_size;         // 变量大小
    gm_size_t alignment;        // 对齐要求
    gm_size_t stack_offset;     // 当前栈偏移量
    graph_node_t *node;         // 指向图的节点
    struct spill_node_t *next;
} spill_node_t;

// 冲突图的边
typedef struct graph_edge_t
{
    graph_node_t *from;         // 源节点
    graph_node_t *to;           // 目的节点
    graph_edge_t *next_edge;    // 下一条边
} graph_edge_t;

// 每个局部变量当成是冲突图的一个节点
typedef struct graph_node_t
{
    graph_edge_t *next_edge;    // 邻接列表法存储
    graph_node_t *next_node;    // 下一个节点指针
    spill_node_t *spill;        // 溢出节点专用

    // 节点的各项信息
    gm_char_t *var_name;        // 变量名
    gm_size_t var_size;         // 变量大小
    gm_size_t alignment;        // 对齐要求
    gm_size_t degree;           // 相邻节点度数
    gm_size_t color;            // 分配的颜色（寄存器）
    gm_bool_t is_precolored;    // 是否是预着色节点（如特定寄存器）
    gm_bool_t is_removed;       // 是否已从图中移除
    gm_bool_t is_spilled;       // 是否被溢出

    // 活跃区域
    gm_size_t start_pos;        // 变量出现的位置
    gm_size_t end_pos;          // 变量结束的位置
} graph_node_t;

// 冲突图
typedef struct graph_t
{
    gm_size_t num_edges;        // 边数
    gm_size_t num_nodes;        // 节点数
    gm_size_t num_colors;       // 寄存器数量

    graph_node_t *node_list;    // 所有节点的链表
} graph_t;



// 单个函数分配结果
typedef struct func_alloc_t
{
    gm_char_t *func_name;       // 函数名
    ir_function *ir_func;
    graph_t *conflict_graph;    // 冲突图
    gm_stack_t *simplify_stack; // 简化栈
    gm_size_t num_gen_regs;     // 通用寄存器数量
    gm_size_t num_arg_regs;     // 预着色参数寄存器数量

    // 栈帧布局信息
    gm_size_t saved_regs_size;
    gm_size_t spill_area_size;
    gm_size_t params_area_size;
    gm_size_t stack_frame_size;

    spill_node_t *spill_list;   // 溢出节点列表
    gm_size_t num_spill;        // 溢出节点数量

    gm_list_t list;
} func_alloc_t;

// 定义图的着色算法结构体
typedef struct graph_color_t
{
    func_alloc_t *func_result;      // 函数分配结果
    gm_size_t num_func;             // 函数数量
    gm_size_t num_gen_regs;         // 可分配通用寄存器数量
    gm_size_t num_arg_regs;         // 可分配参数寄存器数量
    gm_region_t *pool;              // 分配的内存池
} graph_color_t;


GM_PUBLIC graph_color_t* graph_color_create(gm_size_t num_gen_regs, 
    gm_size_t num_arg_regs, gm_size_t pool_size);
GM_PUBLIC gm_bool_t graph_color_run(graph_color_t* gc,
    ir_context_t *ir);
GM_PUBLIC gm_bool_t graph_color_destroy(graph_color_t *gc);


#endif /* __GRAPH_COLOR_H__ */
