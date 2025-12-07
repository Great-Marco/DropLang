

// 寄存器分配算法，主要有图的着色算法和线性扫描算法
// 这里采用图的着色算法
#ifndef __REGISTER_ALLOC_H__
#define __REGISTER_ALLOC_H__

#include "DropLang.h"
#include "ir_gen.h"
#include "gm_stack.h"

#define REG_TAG    "register"

#define REG_FRAME_PTR_NAME      "frame_ptr"
#define REG_STACK_PTR_NAME      "stack_ptr"
#define REG_RETURN_PTR_NAME     "return_ptr"



/*********************** 虚拟寄存器集 ***********************/
// 枚举虚拟寄存器集
typedef enum
{
    // 空位寄存器(用于判空)
    VIRTUAL_REG_NULL = 0,

    // 特殊功能寄存器(固定映射，不参与图的着色)
    VIRTUAL_REG_SPECIAL_MIN = 1,
    VIRTUAL_REG_FRAME = 1,
    VIRTUAL_REG_STACK = 2,
    VIRTUAL_REG_SPECIAL_MAX = 3,

    // 调用约定寄存器(可能参与图的预着色)
    VIRTUAL_REG_CALL_MIN = 3,
    VIRTUAL_REG_RETVAL = 3,
    VIRTUAL_REG_ARG_START = 4,
    VIRTUAL_REG_ARG0 = 4,
    VIRTUAL_REG_ARG1 = 5,
    VIRTUAL_REG_ARG2 = 6,
    VIRTUAL_REG_ARG3 = 7,
    VIRTUAL_REG_ARG4 = 8,
    VIRTUAL_REG_ARG5 = 9,
    VIRTUAL_REG_CALL_MAX = 10,
    VIRTUAL_REG_ARG_NUM = VIRTUAL_REG_CALL_MAX - VIRTUAL_REG_ARG_START,

    // 通用寄存器(参与图着色分配)
    VIRTUAL_REG_GEN_START = 10,
    VIRTUAL_REG_GEN0 = 10,
    VIRTUAL_REG_GEN1 = 11,
    VIRTUAL_REG_GEN2 = 12,
    VIRTUAL_REG_GEN3 = 13,
    VIRTUAL_REG_GEN4 = 14,
    VIRTUAL_REG_GEN5 = 15,
    VIRTUAL_REG_GEN6 = 16,
    VIRTUAL_REG_GEN7 = 17,
    VIRTUAL_REG_GEN8 = 18,
    VIRTUAL_REG_GEN9 = 19,
    VIRTUAL_REG_GEN_MAX = 20,
    VIRTUAL_REG_GEN_NUM = VIRTUAL_REG_GEN_MAX - VIRTUAL_REG_GEN_START,

    VIRTUAL_REG_MAX = 20,
} VIRTUAL_REGISTER_E;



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
} graph_node;



// 冲突图
typedef struct graph
{
    gm_size_t num_edges;        // 边数
    gm_size_t num_nodes;        // 节点数
    gm_size_t num_colors;       // 寄存器数量

    graph_node *node_list;      // 所有节点的链表
} graph;


// 溢出节点
typedef struct spill_node
{
    gm_char_t *name;            // 变量名
    gm_size_t var_size;         // 变量大小
    gm_size_t alignment;        // 对齐要求
    gm_size_t stack_offset;     // 当前栈偏移量
    graph_node *node;           // 指向图的节点
    struct spill_node *next;
} spill_node;


// 单个函数分配结果
typedef struct func_alloc
{
    gm_char_t *func_name;       // 函数名
    ir_function *ir_func;
    graph *conflict_graph;      // 冲突图
    gm_stack_t *simplify_stack; // 简化栈
    gm_size_t num_gen_regs;     // 通用寄存器数量
    gm_size_t num_arg_regs;     // 预着色参数寄存器数量

    // 栈帧布局信息
    gm_size_t stack_frame_size;
    gm_size_t saved_regs_size;
    gm_size_t spill_area_size;
    gm_size_t params_area_size;

    spill_node *spill_list;     // 溢出节点列表
    gm_size_t num_spill;        // 溢出节点数量

    gm_list_t list;
} func_alloc;


// 寄存器分配的上下文
typedef struct register_alloc
{
    ir_context_t *ir;               // IR指令序列

    func_alloc *func_result;        // 函数分配结果
    gm_size_t num_func;             // 函数数量

    // 架构无关的抽象
    gm_size_t num_gen_regs;         // 可分配通用寄存器数量
    gm_size_t num_arg_regs;         // 可分配参数寄存器数量

    gm_char_t **regs_name;          // 全部寄存器的名字
    gm_char_t *frame_ptr;           // 帧指针名
    gm_char_t *stack_ptr;           // 栈指针名
    gm_char_t *return_ptr;          // 返回值寄存器名

    gm_region_t *reg_pool;          // 分配的内存池

} register_alloc_t;




GM_PUBLIC register_alloc_t* register_alloc_init(ir_context_t *ir);
GM_PUBLIC gm_bool_t register_alloc_destroy(register_alloc_t *r);
GM_PUBLIC gm_bool_t register_alloc_apply_ir(register_alloc_t *r);
GM_PUBLIC gm_bool_t register_alloc_start();





#endif /* __REGISTER_ALLOC_H__ */
