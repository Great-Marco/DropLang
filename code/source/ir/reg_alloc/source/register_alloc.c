/**********************************************************
 * 文件名称: register_alloc.c
 * 文件功能: 虚拟寄存器分配的具体实现
 * 
 * 【实现概述】
 * 1. 采用图的着色的算法对局部变量进行虚拟寄存器分配
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 无
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#include "register_alloc.h"

// 定义虚拟寄存器集
virtual_reg_set_t g_virtual_regs_set[VIRTUAL_REG_MAX] =
{
    // 空位寄存器(用于判空)
    {VIRTUAL_REG_NULL, "reg_null"},

    // 特殊功能寄存器(固定映射，不参与图的着色)
    {VIRTUAL_REG_FRAME, "reg_frame"},
    {VIRTUAL_REG_STACK, "reg_stack"},

    // 调用约定寄存器(可能参与图的预着色)
    {VIRTUAL_REG_RETVAL, "reg_retval"},
    {VIRTUAL_REG_ARG0, "reg_arg0"},
    {VIRTUAL_REG_ARG1, "reg_arg1"},
    {VIRTUAL_REG_ARG2, "reg_arg2"},
    {VIRTUAL_REG_ARG3, "reg_arg3"},
    {VIRTUAL_REG_ARG4, "reg_arg4"},
    {VIRTUAL_REG_ARG5, "reg_arg5"},

    // 通用寄存器(参与图着色分配)
    {VIRTUAL_REG_GEN0, "reg_gen0"},
    {VIRTUAL_REG_GEN1, "reg_gen1"},
    {VIRTUAL_REG_GEN2, "reg_gen2"},
    {VIRTUAL_REG_GEN3, "reg_gen3"},
    {VIRTUAL_REG_GEN4, "reg_gen4"},
    {VIRTUAL_REG_GEN5, "reg_gen5"},
    {VIRTUAL_REG_GEN6, "reg_gen6"},
    {VIRTUAL_REG_GEN7, "reg_gen7"},
    {VIRTUAL_REG_GEN8, "reg_gen8"},
    {VIRTUAL_REG_GEN9, "reg_gen9"}
};



// 打印寄存器分配结果
GM_LOCAL gm_bool_t register_alloc_print(register_alloc_t *ra)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == ra, GM_FALSE);

    func_alloc_t *fa = GM_NULL;
    graph_node_t *n = GM_NULL;
    gm_list_t *pos = GM_NULL;
    virtual_reg_set_t *set = GM_NULL;

    GM_PRINTF("*********virtual register alloc result********\n");
    gm_list_for_each(pos, &ra->gc->func_result->list)
    {
        fa = gm_list_entry(pos, func_alloc_t, list);
        if(!fa)
        {
            GM_DEBUG(REG_TAG, "gm_list_entry fail\n");
            return GM_FALSE;
        }
        GM_PRINTF("func:%s\n", fa->func_name);
        GM_PRINTF("name<start:end>\t size\t reg\n");
        for(n = fa->conflict_graph->node_list; n; n = n->next_node)
        {
            if(n->is_spilled)
            {
                GM_PRINTF("%s<%d:%d>\t\t%d\t spill\n",n->var_name,
                    n->start_pos, n->end_pos, n->var_size);
            }
            else
            {
                set = ra->sets+n->color;
                GM_PRINTF("%s<%d:%d>\t\t%d\t%s\n",n->var_name,
                    n->start_pos, n->end_pos, n->var_size, set->name);
            }
        }
    }

    return GM_TRUE;
}


// 应用分配结果到IR
GM_PUBLIC gm_bool_t register_alloc_apply_ir(register_alloc_t *ra)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ra, GM_FALSE);


    return GM_TRUE;
}


// 检查虚拟寄存器编号是否合法
GM_PUBLIC gm_bool_t graph_check_color_is_vaild(VIRTUAL_REGISTER_E id)
{
    return (VIRTUAL_REG_NULL < id  && id < VIRTUAL_REG_MAX);
}


// 根据变量名某个冲突图节点
GM_PUBLIC graph_node_t* graph_find_node_by_name(graph_t* g, gm_char_t *var_name)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == g, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == var_name, GM_NULL);


    for(graph_node_t *n = g->node_list; n; n = n->next_node)
    {
        if(0 == GM_STRCMP(n->var_name, var_name))
        {
            return n;
        }
    }

    return GM_NULL;
}


// 寄存器分配主流程
GM_PUBLIC gm_bool_t register_alloc_start(register_alloc_t *ra)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ra, GM_FALSE);

    GM_DEBUG(REG_TAG, "start\n");

    gm_bool_t is_success = graph_color_run(ra->gc, ra->ir);
    if(is_success)
    {
        GM_DEBUG(REG_TAG, "register_alloc success!\n");
        register_alloc_print(ra);
    }
    else
    {
        GM_DEBUG(REG_TAG, "register_alloc fail!\n");
    }

    // 4、应用分配结果到IR
    // register_alloc_apply_ir(ra);

    GM_DEBUG(REG_TAG, "finish\n");

    return GM_TRUE;
}

// 创建寄存器分配上下文
GM_PUBLIC register_alloc_t* register_alloc_create(ir_context_t *ir)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ir, GM_NULL);

    register_alloc_t *ra = GM_NULL;
    ra = (register_alloc_t*)GM_MALLOC(sizeof(register_alloc_t));
    if(!ra)
    {
        GM_DEBUG(REG_TAG, "ra GM_MALLOC failn");
        return GM_NULL;
    }

    ra->gc = graph_color_create(VIRTUAL_REG_GEN_NUM,
        VIRTUAL_REG_ARG_NUM, REGION_SIZE);
    if(!ra->gc)
    {
        GM_DEBUG(REG_TAG, "ra->gc graph_color_create fail\n");
        GM_FREE(ra);
        return GM_NULL;
    }

    ra->ir = ir;
    ra->num_gen_regs = VIRTUAL_REG_GEN_NUM;
    ra->num_arg_regs = VIRTUAL_REG_ARG_NUM;

    ra->sets = &g_virtual_regs_set;

    return ra;
}

// 销毁寄存器分配上下文
GM_PUBLIC gm_bool_t register_alloc_destroy(register_alloc_t *ra)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ra, GM_FALSE);

    if(ra->gc) graph_color_destroy(ra->gc);
    GM_FREE(ra);

    return GM_TRUE;
}

