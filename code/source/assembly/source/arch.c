

#include "arch.h"

GM_LOCAL target_arch_config *g_target_arch = GM_NULL;

GM_LOCAL gm_bool_t set_x86_arch_config(target_arch_config *target)
{
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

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

    // x86调用约定
    target->argee.name = "cdecl";
    target->argee.params_registers[0] = NO_REGISTER; // 栈传递
    target->argee.return_register = 0; // eax
    target->argee.stack_params_offset = 8; // 跳过返回地址和ebp
    target->argee.is_caller_clean_stack = GM_TRUE;

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_x86_64_arch_config(target_arch_config *target)
{
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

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
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_arm64_arch_config(target_arch_config *target)
{
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_riscv32_arch_config(target_arch_config *target)
{
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t set_riscv64_arch_config(target_arch_config *target)
{
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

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
    GM_PARAM_CHECK(GM_NULL == target, GM_FALSE);

    GM_FREE(target);
    target = GM_NULL;

    return GM_TRUE;
}


GM_PUBLIC gm_size_t get_target_arch_pointer_size(gm_void_t)
{
    return g_target_arch->pointer_size;
}