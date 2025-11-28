

// 寄存器分配算法，主要有图的着色算法和线性扫描算法
// 这里采用图的着色算法
#ifndef __REGISTER_ALLOC_H__
#define __REGISTER_ALLOC_H__

#include "DropLang.h"
#include "ir_gen.h"
#include "gm_stack.h"

#define REG_TAG    "register"

#define NO_REGISTER_ALLOC   0xFFFFFFF


/*********************** 图的着色算法 **********************/

typedef struct graph_edge graph_edge;
typedef struct graph_node graph_node;

// 冲突图的边
typedef struct graph_edge
{
    graph_node *from;           // 源节点
    graph_node *to;             // 目的节点
    graph_edge *next_edge;      // 下一条边
} graph_edge;

// 每个局部变量当成是冲突图的一个节点
typedef struct graph_node
{
    graph_edge *next_edge;      // 邻接列表法存储
    graph_node *next_node;      // 下一个节点指针

    // 节点的各项信息
    gm_char_t *var_name;        // 变量名
    gm_size_t degree;           // 相邻节点度数
    gm_size_t color;            // 分配的颜色（寄存器）
    gm_bool_t is_precolored;    // 是否是预着色节点（如特定寄存器）
    gm_bool_t is_removed;       // 是否已从图中移除
    gm_bool_t is_spilled;       // 是否被溢出

    // 活跃区域
    gm_size_t start_pos;        // 变量出现的位置
    gm_size_t end_pos;          // 变量结束的位置


} graph_node;



// 冲突图
typedef struct graph
{
    gm_size_t num_edges;        // 边数
    gm_size_t num_nodes;        // 节点数
    gm_size_t num_colors;       // 寄存器数量
    gm_bool_t *used_color;      // 使用过的寄存器数组

    graph_node *node_list;      // 所有节点的链表

    gm_region_t *pool;          // 分配的内存池

} graph;


// 寄存器分配的上下文
typedef struct register_alloc
{
    ir_context_t *ir;           // IR指令序列
    graph *conflict_graph;      // 冲突图

    gm_stack_t *simplify_stack; // 简化栈


    // 寄存器的名称
    gm_char_t **reigister_name;
    gm_size_t num_registers;

} register_alloc_t;




GM_PUBLIC register_alloc_t* register_alloc_init(ir_context_t *ir);
GM_PUBLIC gm_bool_t register_alloc_destroy(register_alloc_t *r);
GM_PUBLIC gm_bool_t register_alloc_apply_ir(register_alloc_t *r);
GM_PUBLIC gm_bool_t register_alloc_start();





#endif /* __REGISTER_ALLOC_H__ */
