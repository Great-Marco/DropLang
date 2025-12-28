/**********************************************************
 * 文件名称: arch.c
 * 文件功能: 系统架构的具体实现
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 略
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#include "arch.h"

GM_LOCAL target_arch_config *g_target_arch = GM_NULL;

GM_LOCAL gm_bool_t set_x86_arch_config(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    target->arch = ARCH_X86;
    target->name = ARCH_X86_NAME;

    target->pointer_size = 4;
    target->word_size = 4;
    target->stack_alignment = 4;
    target->stack_grows_down = GM_TRUE;     // 栈向下生长

    // x86通用寄存器描述
    register_desc regs[] =
    {
        {"eax", 0, GM_TRUE, GM_FALSE, GM_TRUE, GM_TRUE},
        {"ecx", 1, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"edx", 2, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"ebx", 3, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"esi", 4, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"edi", 5, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"ebp", 6, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"esp", 7, GM_FALSE, GM_FALSE, GM_FALSE, GM_FALSE}
    };

    // 配置寄存器集合
    GM_MEMCPY((gm_void_t*)target->registers, regs, sizeof(regs));
    target->num_registers = 8;
    target->num_alloc_registers = 6;    // 排除ebp, esp

    // 寄存器映射
    reg_mapper map[] = 
    {
        {VIRTUAL_REG_NULL, NULL},
        {VIRTUAL_REG_FRAME, &target->registers[6]},
        {VIRTUAL_REG_STACK, &target->registers[7]},
        {VIRTUAL_REG_RETVAL, &target->registers[0]},
        {VIRTUAL_REG_ARG0, NULL},
        {VIRTUAL_REG_ARG1, NULL},
        {VIRTUAL_REG_ARG2, NULL},
        {VIRTUAL_REG_ARG3, NULL},
        {VIRTUAL_REG_ARG4, NULL},
        {VIRTUAL_REG_ARG5, NULL},
        {VIRTUAL_REG_GEN0, &target->registers[3]},
        {VIRTUAL_REG_GEN1, &target->registers[4]},
        {VIRTUAL_REG_GEN2, &target->registers[5]},
        {VIRTUAL_REG_GEN3, &target->registers[0]},
        {VIRTUAL_REG_GEN4, &target->registers[1]},
        {VIRTUAL_REG_GEN5, &target->registers[2]},
        {VIRTUAL_REG_GEN6, NULL},
        {VIRTUAL_REG_GEN7, NULL},
        {VIRTUAL_REG_GEN8, NULL},
        {VIRTUAL_REG_GEN9, NULL},
    };
    GM_MEMCPY((gm_void_t*)target->map, map, sizeof(map));

    target->num_temp_registers = 2;
    target->temp_reg_pool[0] = &target->registers[1];   // "ecx"
    target->temp_reg_pool[1] = &target->registers[2];   // "edx"

    // x86调用约定
    target->argee.name = "cdecl";
    target->argee.params_registers[0] = NO_REGISTER; // 栈传递
    target->argee.return_register = 0; // eax
    target->argee.stack_params_offset = 8; // 跳过返回地址和ebp
    target->argee.is_caller_clean_stack = GM_TRUE;

    return GM_TRUE;
}

GM_PUBLIC gm_bool_t get_temp_reg(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);
    gm_size_t reg_id = 0;

    // 遍历临时寄存器池，查找可用的临时寄存器
    for(gm_size_t i = 0; i < target->num_temp_registers; i++)
    {
        reg_id = target->temp_reg_pool[i]->id;
        if(target->reg_usage_map[reg_id])
        {
            
        }
    }


}


GM_PUBLIC gm_bool_t reg_usage_map_clear(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    GM_MEMSET((gm_void_t*)target->reg_usage_map, 0, sizeof(gm_bool_t) * target->num_alloc_registers);

    return GM_TRUE;
}

GM_PUBLIC register_desc* reg_virtual_to_physical(target_arch_config *target,
    VIRTUAL_REGISTER_E id)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_NULL);

    if(id <= VIRTUAL_REG_NULL && id >= VIRTUAL_REG_MAX)
    {
        return GM_NULL;
    }

    return target->map[id].physical_reg;
}

GM_PUBLIC gm_bool_t reg_usage_map_set(target_arch_config *target, gm_size_t id)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    target->reg_usage_map[id] = GM_TRUE;

    return GM_TRUE;
}


GM_LOCAL gm_bool_t set_x86_64_arch_config(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    target->arch = ARCH_X86_64;
    target->name = ARCH_X86_64_NAME;

    target->pointer_size = 8;
    target->word_size = 8;
    target->stack_alignment = 16;
    target->stack_grows_down = GM_TRUE;     // 栈向下生长

    // x86_64通用寄存器描述
    register_desc regs[] =
    {
        {"rax", 0, GM_TRUE, GM_FALSE, GM_FALSE, GM_TRUE},
        {"rcx", 1, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"rdx", 2, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"rbx", 3, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"rsp", 4, GM_FALSE, GM_FALSE, GM_FALSE, GM_FALSE},
        {"rbp", 5, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"rsi", 6, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"rdi", 7, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"r8",  8, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"r9",  9, GM_TRUE, GM_FALSE, GM_TRUE, GM_FALSE},
        {"r10", 10, GM_TRUE, GM_FALSE, GM_FALSE, GM_FALSE},
        {"r11", 11, GM_TRUE, GM_FALSE, GM_FALSE, GM_FALSE},
        {"r12", 12, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"r13", 13, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"r14", 14, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE},
        {"r15", 15, GM_FALSE, GM_TRUE, GM_FALSE, GM_FALSE}
    };

    GM_MEMCPY(target->registers, regs, sizeof(regs));
    target->num_registers = 16;
    target->num_alloc_registers = 14; // 排除rsp, rbp

    // System V AMD64调用约定
    target->argee.name = "sysv";
    target->argee.params_registers[0] = 7;  // rdi
    target->argee.params_registers[1] = 6;  // rsi
    target->argee.params_registers[2] = 2;  // rdx
    target->argee.params_registers[3] = 1;  // rcx
    target->argee.params_registers[4] = 8;  // r8
    target->argee.params_registers[5] = 9;  // r9
    target->argee.return_register = 0;      // rax
    target->argee.stack_params_offset = 8;
    target->argee.is_caller_clean_stack = GM_FALSE;

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_arm32_arch_config(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_arm64_arch_config(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_riscv32_arch_config(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_riscv64_arch_config(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}


// 目标架构初始化
GM_PUBLIC target_arch_config* target_arch_config_init(TARGET_ARCH_E arch)
{
    if(g_target_arch)
    {
        return g_target_arch;
    }

    g_target_arch = (target_arch_config*)GM_MALLOC(sizeof(target_arch_config));
    if(GM_NULL == g_target_arch)
    {
        GM_DEBUG(ARCH_TAG, "g_target_arch GM_MALLOC fail\n");
        return GM_NULL;
    }

    switch (arch)
    {
        case ARCH_X86:
            set_x86_arch_config(g_target_arch);
            break;

        case ARCH_X86_64:
            set_x86_64_arch_config(g_target_arch);
            break;
        case ARCH_ARM32:
            set_arm32_arch_config(g_target_arch);
            break;
        case ARCH_ARM64:
            set_arm64_arch_config(g_target_arch);
            break;
        case ARCH_RISCV32:
            set_riscv32_arch_config(g_target_arch);
            break;
        case ARCH_RISCV64:
            set_riscv64_arch_config(g_target_arch);
            break;
        default:
            break;
    }

    return g_target_arch;
}

GM_PUBLIC gm_bool_t target_arch_config_destroy(target_arch_config *target)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    GM_FREE(target);
    target = GM_NULL;

    return GM_TRUE;
}


GM_PUBLIC gm_size_t get_target_arch_pointer_size(gm_void_t)
{
    return g_target_arch->pointer_size;
}