/*************************************************************
 * 文件名称: arch.h
 * 文件功能: 定义系统架构公共接口
 * 
 * 【模块概述】
 * 略
 * 
 * 【使用说明】
 * 1. 略
 * 
 * 【注意事项】
 * 1. 未完善
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#ifndef __ARCH_H__
#define __ARCH_H__

#include "DropLang.h"
#include "register_alloc.h"

#define NO_REGISTER             -1
#define MAX_REGISTERS           16
#define ARCH_TAG                "arch"

#define ARCH_X86_NAME           "ARCH_X86"
#define ARCH_X86_64_NAME        "ARCH_X86_64"
#define ARCH_ARM32_NAME         "ARCH_ARM32"
#define ARCH_ARM64_NAME         "ARCH_ARM64"
#define ARCH_RISCV32_NAME       "ARCH_RISCV32"
#define ARCH_RISCV64_NAME       "ARCH_RISCV64"


// 目标架构枚举
typedef enum
{
    ARCH_X86,
    ARCH_X86_64,
    ARCH_ARM32,
    ARCH_ARM64,
    ARCH_RISCV32,
    ARCH_RISCV64
} TARGET_ARCH_E;


// 通用寄存器描述
typedef struct register_desc
{
    gm_char_t *name;                // 寄存器名字
    gm_size_t id;                   // 寄存器对应的编号
    gm_size_t word_size;            // 寄存器大小

    gm_bool_t is_caller_saved;      // 是否由调用者保存
    gm_bool_t is_callee_saved;      // 是否由被调用者保存
    gm_bool_t is_params;            // 是否可用于参数传递
    gm_bool_t is_return;            // 是否可用于返回值
} register_desc;

// 寄存器映射单元
typedef struct reg_mapper
{
    VIRTUAL_REGISTER_E virtual_id;
    register_desc *physical_reg;
} reg_mapper;


// 函数调用约定配置
typedef struct calling_agreement
{
    gm_char_t *name;                    // 调用约定名称
    gm_size_t params_registers[6];      // 传参的寄存器序列
    gm_size_t return_register;          // 返回值寄存器ID
    gm_size_t stack_params_offset;      // 栈参数起始偏移大小
    gm_bool_t is_caller_clean_stack;    // 是否由调用者清理栈

} calling_agreement;

// 目标架构配置
typedef struct target_arch_config
{
    TARGET_ARCH_E arch;             // 目标架构枚举
    gm_char_t *name;                // 目标架构名称

    gm_size_t pointer_size;         // 指针大小
    gm_size_t word_size;            // 字的大小

    gm_size_t stack_alignment;      // 栈对齐要求
    gm_bool_t stack_grows_down;     // 栈生长方向是否向下

    calling_agreement argee;        // 调用约定

    register_desc registers[MAX_REGISTERS];     // 寄存器集合
    gm_bool_t reg_usage_map[MAX_REGISTERS];     // 寄存器使用情况位图
    register_desc *temp_reg_pool[6];         // 临时寄存器池
    reg_mapper map[VIRTUAL_REG_MAX];    // 寄存器映射集合
    gm_size_t num_registers;        // 寄存器总数量
    gm_size_t num_alloc_registers;  // 可分配寄存器数量
    gm_size_t num_temp_registers;   // 临时寄存器数量

} target_arch_config;



GM_PUBLIC target_arch_config* target_arch_config_init(TARGET_ARCH_E arch);
GM_PUBLIC gm_bool_t target_arch_config_destroy(target_arch_config *target);
GM_PUBLIC gm_size_t get_target_arch_pointer_size(gm_void_t);

GM_PUBLIC gm_bool_t reg_usage_map_set(target_arch_config *target, gm_size_t id);
GM_PUBLIC gm_bool_t reg_usage_map_clear(target_arch_config *target);
GM_PUBLIC register_desc* reg_virtual_to_physical(target_arch_config *target,
    VIRTUAL_REGISTER_E id);



#endif /* __ARCH_H__ */
