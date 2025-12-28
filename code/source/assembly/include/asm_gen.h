/*************************************************************
 * 文件名称: asm_gen.h
 * 文件功能: 定义生成汇编代码的公共接口
 * 
 * 【模块概述】
 * 1. 略
 * 
 * 【使用说明】
 * 1. 略
 * 
 * 【注意事项】
 * 1. 未完成实现
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/

#ifndef __ASM_GEN_H__
#define __ASM_GEN_H__

#include "DropLang.h"
#include "gm_file.h"
#include "register_alloc.h"
#include "arch.h"

#define ASM_TAG      "asm"

// 操作数状态
typedef enum
{
    OPERAND_UNKNOWN,        // 未知状态
    OPERAND_SPILLED,        // 需要溢出处理
    OPERAND_REGISTER,       // 已分配寄存器
    OPERAND_IMMEDIATE       // 立即数
} operand_status_t;


typedef struct operand_analysis
{
    operand_status_t status;
    gm_char_t *operand_name;
    gm_char_t *reg_name;
    gm_char_t *stack_addr;
    gm_size_t stack_offset;
} operand_analysis_t;


typedef struct instr_analysis
{
    ir_instruction *instr;
    operand_analysis_t dst_analysis;
    operand_analysis_t src1_analysis;
    operand_analysis_t src2_analysis;
}instr_analysis_t;


typedef struct asm_context
{
    target_arch_config *target_arch;
    register_alloc_t *reg_alloc;

    gm_size_t count;
    gm_char_t *file_name;
    gm_file_buffer_t *file_buff;
    func_alloc_t *current_func;
    instr_analysis_t current_analysis;

    gm_size_t current_stack_offset;
    gm_size_t frame_size;

} asm_context_t;


GM_PUBLIC asm_context_t* asm_init(register_alloc_t *reg_alloc,
    target_arch_config *target, gm_char_t *file_name);
GM_PUBLIC gm_bool_t asm_generate();
GM_PUBLIC gm_bool_t asm_destroy(asm_context_t *asm);




#endif /* __ASM_GEN_H__ */