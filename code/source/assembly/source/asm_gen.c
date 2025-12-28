/**********************************************************
 * 文件名称: asm_gen.c
 * 文件功能: 生成汇编代码的具体实现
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

#include "asm_gen.h"

GM_LOCAL asm_context_t* g_asm_context = GM_NULL;



/************************** x86汇编相关 ***********************/

// 重置指令分析结果
GM_LOCAL gm_bool_t reset_current_instr_analysis(instr_analysis_t *analysis)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == analysis, GM_FALSE);

    GM_MEMSET((gm_void_t*)analysis, 0, sizeof(instr_analysis_t));
    return GM_TRUE;
}


// 分析操作数寄存器分配结果
GM_LOCAL gm_bool_t analyze_operand(asm_context_t *asm,
    gm_char_t *var_name, func_alloc_t *func_alloc_t, operand_analysis_t *result)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == func_alloc_t, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == result, GM_FALSE);

    graph_node_t *node = GM_NULL;
    register_desc *reg = GM_NULL;

    if(GM_NULL == var_name)
    {
        return GM_FALSE;
    }

    result->operand_name = var_name;

    node = graph_find_node_by_name(func_alloc_t->conflict_graph, var_name);

    // 可能是常数或者未分配变量，大多数为常数，直接返回原名
    if(GM_NULL == node)
    {
        result->status = OPERAND_IMMEDIATE;
        return GM_TRUE;
    }

    // 溢出节点需要标记一下
    if(node->is_spilled)
    {
        result->status = OPERAND_SPILLED;
        result->stack_offset = node->spill->stack_offset;
        return GM_TRUE;
    }

    // 非溢出的节点直接映射寄存器
    reg = reg_virtual_to_physical(asm->target_arch, node->color);
    if(reg)
    {
        result->status = OPERAND_REGISTER;
        result->reg_name = reg->name;
        reg_usage_map_set(asm->target_arch, reg->id);
        return GM_TRUE;
    }
    else if(graph_check_color_is_vaild(node->color))
    {
        // 物理寄存器数量小于虚拟寄存器数量，需要溢出处理或者借用临时寄存器
        result->status = OPERAND_SPILLED;
        return GM_TRUE;
    }
    
    return GM_FALSE;
}


// 根据变量名获取操作数地址
GM_LOCAL gm_char_t* get_operand_address(asm_context_t *asm,
    gm_char_t *var_name, func_alloc_t *func_alloc_t, gm_char_t *buff)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == var_name, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == func_alloc_t, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, GM_NULL);


    graph_node_t *n = GM_NULL;

    // 根据变量名查找在冲突图中的节点
    for(n = func_alloc_t->conflict_graph->node_list; n; n = n->next_node)
    {
        if(0 == GM_STRCMP(n->var_name, var_name))
        {
            break;
        }
    }

    // 可能是常数或者未分配变量，直接返回
    if(GM_NULL == n)
    {
        return var_name;
    }

    // 节点需要做溢出处理，返回内存地址
    if(n->is_spilled && n->spill)
    {
        GM_SPRINTF(buff, "-%d(%%ebp)", n->spill->stack_offset);
        return buff;
    }

    // 映射虚拟寄存器为物理寄存器

}


// 赋值指令翻译
GM_LOCAL gm_bool_t asm_x86_gen_assign_instr(asm_context_t *asm)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);

    gm_char_t *temp_reg = GM_NULL;
    gm_file_buffer_t *fb = asm->file_buff;
    instr_analysis_t *analysis = &asm->current_analysis;

    // 根据操作数状态智能选择生成策略
    if(analysis->src1_analysis.status == OPERAND_SPILLED &&
        analysis->dst_analysis.status == OPERAND_SPILLED)
    {
        // 情况1：内存到内存的赋值（需要临时寄存器）
        // temp_reg = instr_preanalyzer_get_available_temp(preanalyzer, analysis);
        if(temp_reg)
        {
            gm_file_buffer_write(fb, "    movl %s, %%%s\n", analysis->src1_analysis.stack_addr, temp_reg);
            gm_file_buffer_write(fb, "    movl %%%s, %s\n", temp_reg, analysis->dst_analysis.stack_addr);
            return GM_TRUE;
        }
    }
    else if(analysis->src1_analysis.status == OPERAND_SPILLED &&
        analysis->dst_analysis.status == OPERAND_REGISTER)
    {
        // 情况2：内存到寄存器的赋值
        return GM_TRUE;
    }
    else if(analysis->src1_analysis.status == OPERAND_REGISTER &&
        analysis->dst_analysis.status == OPERAND_SPILLED)
    {
        // 情况3：寄存器到内存的赋值
        return GM_TRUE;
    }
    else if(analysis->src1_analysis.status == OPERAND_REGISTER &&
        analysis->dst_analysis.status == OPERAND_REGISTER)
    {
        // 情况4：寄存器到寄存器的赋值
        gm_file_buffer_write(fb, "    movl %%%s, %%%s\n", 
            analysis->src1_analysis.reg_name, analysis->dst_analysis.reg_name);
        return GM_TRUE;
    }
    else if(analysis->src1_analysis.status == OPERAND_IMMEDIATE &&
        analysis->dst_analysis.status == OPERAND_REGISTER)
    {
        // 情况5：立即数到寄存器的赋值
        gm_file_buffer_write(fb, "    movl $%s, %%%s\n", 
            analysis->src1_analysis.operand_name, analysis->dst_analysis.reg_name);
        return GM_TRUE;
    }


    return GM_FALSE;
}

GM_LOCAL gm_bool_t asm_x86_gen_return_instr(asm_context_t *asm)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);

    gm_file_buffer_t *fb = asm->file_buff;
    instr_analysis_t *analysis = &asm->current_analysis;

    if(analysis->src1_analysis.status == OPERAND_REGISTER)
    {
        gm_file_buffer_write(fb, "    movl %%%s, %%%s\n",
            analysis->src1_analysis.reg_name, "eax");
            
        return GM_TRUE;
    }
    else if(analysis->src1_analysis.status == OPERAND_SPILLED)
    {
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 生成打印函数，验证结果
GM_LOCAL gm_bool_t asm_x86_gen_func_printf(asm_context_t *asm)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);

    gm_file_buffer_t *fb = asm->file_buff;

    gm_file_buffer_write(fb, "    # 打印返回值用于验证\n");
    gm_file_buffer_write(fb, "    pushl %%eax\n");
    gm_file_buffer_write(fb, "    pushl $format\n");
    gm_file_buffer_write(fb, "    call printf\n");
    gm_file_buffer_write(fb, "    addl $8, %%esp\n");

    return GM_TRUE;
}


// 生成函数序言
GM_LOCAL gm_bool_t asm_x86_gen_func_head(asm_context_t *asm,
    func_alloc_t *f_alloc)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == f_alloc, GM_FALSE);

    gm_file_buffer_t *fb = asm->file_buff;

    // 重置栈偏移
    asm->current_stack_offset = 8; // 跳过返回地址和旧的ebp
    
    // 计算总栈帧大小
    asm->frame_size = f_alloc->spill_area_size + 
                        f_alloc->saved_regs_size + 
                        f_alloc->params_area_size;

    gm_file_buffer_write(fb, "; 函数序言\n");
    gm_file_buffer_write(fb, "    pushl %%ebp\n");
    gm_file_buffer_write(fb, "    movl %%esp, %%ebp\n");

    if (asm->frame_size > 0)
    {
        gm_file_buffer_write(fb, "    subl $%d, %%esp\n", asm->frame_size);
    }

    return GM_TRUE;
}

// 生成函数尾声
GM_LOCAL gm_bool_t asm_x86_gen_func_tail(asm_context_t *asm)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);

    gm_file_buffer_t *fb = asm->file_buff;

    gm_file_buffer_write(fb, "; 函数尾声\n");

    if (asm->frame_size > 0)
    {
        gm_file_buffer_write(fb, "    addl $%d, %%esp\n", asm->frame_size);
    }

    gm_file_buffer_write(fb, "    movl %%esp, %%ebp\n");
    gm_file_buffer_write(fb, "    popl %%ebp\n");
    gm_file_buffer_write(fb, "    ret\n");

    asm->frame_size = 0;
    asm->current_stack_offset = 0;

    return GM_TRUE;
}


// 生成单条x86汇编指令
GM_LOCAL gm_bool_t asm_x86_gen_single_instr(asm_context_t *asm,
    ir_instruction *instr, func_alloc_t *f_alloc)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == instr, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == f_alloc, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    gm_char_t *dst_operand = GM_NULL;
    gm_char_t *src1_operand = GM_NULL;
    gm_char_t *src2_operand = GM_NULL;

    // 先预知结果
    if (IR_LABEL != instr->type)
    {
        reset_current_instr_analysis(&asm->current_analysis);
        analyze_operand(asm, instr->dst, f_alloc, &asm->current_analysis.dst_analysis);
        analyze_operand(asm, instr->src1, f_alloc, &asm->current_analysis.src1_analysis);
        analyze_operand(asm, instr->src2, f_alloc, &asm->current_analysis.src2_analysis);
    }

    switch (instr->type)
    {
        case IR_NONE:
            break;
        case IR_LABEL:
            status = GM_TRUE;
            break;
        case IR_ASSIGN:
            status = asm_x86_gen_assign_instr(asm);
            break;
        case IR_BINARY_OP:
            break;
        case IR_UNARY_OP:
            break;
        case IR_JUMP:
            break;
        case IR_COND_JUMP:
            break;
        case IR_FUNCTION_CALL:
            break;
        case IR_RETURN:
            status = asm_x86_gen_return_instr(asm);
            break;
        case IR_LOAD:
            break;
        case IR_STORE:
            break;
        case IR_ALLOCA:
            status = GM_TRUE;
            break;
        default:
            break;
    }


    return status;
}

// 生成单个函数的x86汇编
GM_LOCAL gm_bool_t asm_x86_gen_func(asm_context_t* asm, func_alloc_t *f_alloc)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == f_alloc, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    gm_list_t *pos1 = GM_NULL;
    gm_list_t *pos2 = GM_NULL;
    func_alloc_t *func_entry = GM_NULL;
    ir_function *ir_func = GM_NULL;
    ir_baisc_block *baisc_block = GM_NULL;
    ir_instruction *ir_instr = GM_NULL;

    asm_x86_gen_func_head(asm, f_alloc);

    gm_list_for_each(pos1, &f_alloc->ir_func->entry_block->list)
    {
        baisc_block = gm_list_entry(pos1, ir_baisc_block, list);
        if(GM_NULL == baisc_block)
        {
            GM_DEBUG(ASM_TAG, "gm_list_entry fail\n");
            return GM_FALSE;
        }

        gm_list_for_each(pos2, &baisc_block->instr->list)
        {
            ir_instr = gm_list_entry(pos2, ir_instruction, list);
            if(GM_NULL == ir_instr)
            {
                GM_DEBUG(ASM_TAG, "gm_list_entry fail\n");
                return GM_FALSE;
            }
            asm->current_analysis.instr = ir_instr;
            status = asm_x86_gen_single_instr(asm, ir_instr, f_alloc);
            if(GM_FALSE == status)
            {
                GM_DEBUG(ASM_TAG, "asm_x86_gen_single_instr fail\n");
                return GM_FALSE;
            }
        }
    }

    asm_x86_gen_func_tail(asm);

    return GM_TRUE;
}


// 生成x86汇编
GM_LOCAL gm_bool_t asm_x86_generate(asm_context_t* asm)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    gm_list_t *pos = GM_NULL;
    func_alloc_t *func_entry = GM_NULL;

    

    // 遍历IR指令序列
    gm_list_for_each(pos, &asm->reg_alloc->gc->func_result->list)
    {
        func_entry = gm_list_entry(pos, func_alloc_t, list);
        if(GM_NULL == func_entry)
        {
            GM_DEBUG(ASM_TAG, "gm_list_entry fail\n");
            return GM_FALSE;
        }

        asm->current_func = func_entry;
        // TODO：注意区分全局变量和函数，目前没有实现全局变量识别
        // 这里简单一点，注意区分不同函数名，_main只能有一个
        gm_file_buffer_write(asm->file_buff, ".text\n");
        gm_file_buffer_write(asm->file_buff, "_main:\n");
        status = asm_x86_gen_func(asm, func_entry);
        if(GM_FALSE == status)
        {
            GM_DEBUG(ASM_TAG, "asm_x86_gen_func fail\n");
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}



// 汇编上下文初始化
GM_PUBLIC asm_context_t* asm_init(register_alloc_t *reg_alloc,
    target_arch_config *target, gm_char_t *file_name)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == reg_alloc, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == target, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == file_name, GM_NULL);

    if(g_asm_context)
    {
        return g_asm_context;
    }

    g_asm_context = (asm_context_t*)GM_MALLOC(sizeof(asm_context_t));
    if(GM_NULL == g_asm_context)
    {
        GM_DEBUG(ASM_TAG, "g_asm_context GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)g_asm_context, 0, sizeof(asm_context_t));

    g_asm_context->file_buff = gm_file_buffer_create(file_name, FILE_WRITE_ONLY, FILE_BUFF_SIZE);
    if(GM_NULL == g_asm_context->file_buff)
    {
        GM_DEBUG(ASM_TAG, "file_buff gm_file_buffer_create fail\n");
        return GM_NULL;
    }

    g_asm_context->target_arch = target;
    g_asm_context->reg_alloc = reg_alloc;
    g_asm_context->file_name = file_name;

    return g_asm_context;
}

// 汇编上下文销毁
GM_PUBLIC gm_bool_t asm_destroy(asm_context_t *asm)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == asm, GM_FALSE);

    gm_file_buffer_destroy(asm->file_buff);

    return GM_TRUE;
}

// 汇编生成
GM_PUBLIC gm_bool_t asm_generate()
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == g_asm_context, GM_FALSE);
    gm_bool_t status = GM_FALSE;

    // 打开文件缓冲区
    gm_file_buffer_open(g_asm_context->file_buff);

    // 根据架构来选择生成对应的汇编，这里先实现x86汇编
    status = asm_x86_generate(g_asm_context);
    if(status)
    {
        GM_DEBUG(ASM_TAG, "asm_x86_generate success!\n");
    }
    else
    {
        GM_DEBUG(ASM_TAG, "asm_x86_generate fail!\n");
    }

    gm_file_buffer_close(g_asm_context->file_buff);

    return status;
}
