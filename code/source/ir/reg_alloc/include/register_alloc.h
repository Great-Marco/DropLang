/*************************************************************
 * 文件名称: register_alloc.h
 * 文件功能: 定义虚拟寄存器分配的公共接口
 * 
 * 【模块概述】
 * 1. 通过抽象出一层虚拟寄存器分配，解耦出x86和arm等架构的寄存器分配
 * 
 * 【使用说明】
 * 1. 使用register_alloc_create() 初始化
 * 2. 使用register_alloc_start() 进行开始分配
 * 3. register_alloc_destroy() 销毁
 * 
 * 【注意事项】
 * 1. 目前分配算法使用图的着色算法，可以考虑扩展线性扫描
 * 2. 目前只实现局部变量和临时变量的寄存器分配，参数变量等为未实现
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __REGISTER_ALLOC_H__
#define __REGISTER_ALLOC_H__

#include "DropLang.h"
#include "graph_color.h"

#define REG_TAG    "register"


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


// 虚拟寄存器集
typedef struct virtual_reg_set
{
    VIRTUAL_REGISTER_E num;     // 编号
    gm_char_t *name;            // 名字
} virtual_reg_set_t;

// 寄存器分配的上下文
typedef struct register_alloc
{
    ir_context_t *ir;               // IR指令序列
    graph_color_t *gc;              // 图的着色算法结构体

    gm_size_t num_gen_regs;         // 可分配通用寄存器数量
    gm_size_t num_arg_regs;         // 可分配参数寄存器数量

    virtual_reg_set_t *sets;        // 全部寄存器的名字

} register_alloc_t;



GM_PUBLIC register_alloc_t* register_alloc_create(ir_context_t *ir);
GM_PUBLIC gm_bool_t register_alloc_destroy(register_alloc_t *ra);
GM_PUBLIC gm_bool_t register_alloc_apply_ir(register_alloc_t *ra);
GM_PUBLIC gm_bool_t register_alloc_start(register_alloc_t *ra);

GM_PUBLIC graph_node_t* graph_find_node_by_name(graph_t* g, gm_char_t *var_name);
GM_PUBLIC gm_bool_t graph_check_color_is_vaild(VIRTUAL_REGISTER_E id);


#endif /* __REGISTER_ALLOC_H__ */
