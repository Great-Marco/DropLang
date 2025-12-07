


#include "register_alloc.h"

GM_LOCAL register_alloc_t *g_register_alloc = GM_NULL;

// 定义虚拟寄存器集名字
gm_char_t *g_virtual_regs_name[VIRTUAL_REG_MAX] =
{
    // 空位寄存器(用于判空)
    "reg_null",

    // 特殊功能寄存器(固定映射，不参与图的着色)
    "reg_frame",
    "reg_stack",

    // 调用约定寄存器(可能参与图的预着色)
    "reg_retval",
    "reg_arg0",
    "reg_arg1",
    "reg_arg2",
    "reg_arg3",
    "reg_arg4",
    "reg_arg5",

    // 通用寄存器(参与图着色分配)
    "reg_gen0",
    "reg_gen1",
    "reg_gen2",
    "reg_gen3",
    "reg_gen4",
    "reg_gen5",
    "reg_gen6",
    "reg_gen7",
    "reg_gen8",
    "reg_gen9"
};


// 内存池分配
GM_LOCAL gm_void_t* regs_pool_alloc(gm_size_t size)
{
    return gm_region_alloc(g_register_alloc->reg_pool, size);
}

// 创建图
GM_LOCAL graph* graph_create(gm_size_t colors)
{
    graph *g = GM_NULL;
    g = (graph*)regs_pool_alloc(sizeof(graph));
    if(GM_NULL == g)
    {
        GM_DEBUG(REG_TAG, "g regs_pool_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)g, 0, sizeof(graph));

    g->num_colors = colors;

    return g;
}

// 创建单个函数分配结果
GM_LOCAL func_alloc* func_alloc_create(gm_char_t *func_name,
    gm_size_t num_gen_regs, gm_size_t num_arg_regs)
{
    GM_PARAM_CHECK(GM_NULL == func_name, GM_NULL);

    func_alloc *f = GM_NULL;
    f = (func_alloc*)regs_pool_alloc(sizeof(func_alloc));
    if(GM_NULL == f)
    {
        GM_DEBUG(REG_TAG, "f regs_pool_alloc fail\n");
        return GM_NULL;
    }

    f->conflict_graph = graph_create(num_gen_regs);
    if(GM_NULL == f->conflict_graph)
    {
        GM_DEBUG(REG_TAG, "graph_create fail\n");
        return GM_NULL;
    }

    f->simplify_stack = gm_stack_create(REGION_SIZE);
    if(GM_NULL == f->simplify_stack)
    {
        GM_DEBUG(REG_TAG, "gm_stack_create fail\n");
        return GM_NULL;
    }

    gm_list_init(&f->list);
    f->func_name = func_name;
    f->num_arg_regs = num_arg_regs;
    f->num_gen_regs = num_gen_regs;

    f->stack_frame_size = 0;
    f->saved_regs_size = 0;
    f->spill_area_size = 0;
    f->params_area_size = 0;

    f->spill_list = GM_NULL;
    f->num_spill = 0;

    return f;
}

// 添加单个函数分配结果
GM_LOCAL gm_bool_t func_alloc_add(register_alloc_t *r, func_alloc *f)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);

    gm_list_insert_tail(&r->func_result->list, &f->list);
    r->num_func++;

    return GM_TRUE;
}



// 创建冲突图的节点
GM_LOCAL graph_node* graph_node_create(gm_char_t *var_name,
    gm_size_t var_size, gm_size_t start_pos, gm_size_t end_pos)
{
    GM_PARAM_CHECK(GM_NULL == var_name, GM_NULL);

    graph_node *n = GM_NULL;
    n = (graph_node*)regs_pool_alloc(sizeof(graph_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(REG_TAG, "n regs_pool_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)n, 0, sizeof(graph_node));

    n->var_name = var_name;
    n->var_size = var_size;
    n->start_pos = start_pos;
    n->end_pos = end_pos;
    n->color = VIRTUAL_REG_NULL;

    return n;
}

// 把节点加入到冲突图中
GM_LOCAL gm_bool_t graph_add_node(graph *g, graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    g->num_nodes++;
    n->next_node = g->node_list;
    g->node_list = n;

    return GM_TRUE;
}


// 添加冲突图的边
GM_LOCAL gm_bool_t* graph_add_edge(graph *g,
    graph_node *n1, graph_node *n2)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n1, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n2, GM_FALSE);

    graph_edge *edge1_to_2 = GM_NULL;
    graph_edge *edge2_to_1 = GM_NULL;
    edge1_to_2 = (graph_edge*)regs_pool_alloc(sizeof(graph_edge));
    if(GM_NULL == edge1_to_2)
    {
        GM_DEBUG(REG_TAG, "e regs_pool_alloc fail\n");
        return GM_FALSE;
    }

    edge2_to_1 = (graph_edge*)regs_pool_alloc(sizeof(graph_edge));
    if(GM_NULL == edge2_to_1)
    {
        GM_DEBUG(REG_TAG, "e regs_pool_alloc fail\n");
        return GM_FALSE;
    }

    // 添加边n1->n2
    edge1_to_2->from = n1;
    edge1_to_2->to = n2;
    edge1_to_2->next_edge = n1->next_edge;
    n1->next_edge = edge1_to_2;
    n1->degree++;
    g->num_edges++;

    // 添加边n2->n1
    edge2_to_1->from = n2;
    edge2_to_1->to = n1;
    edge2_to_1->next_edge = n2->next_edge;
    n2->next_edge = edge2_to_1;
    n2->degree++;
    g->num_edges++;

    return GM_TRUE;
}


// 检查活跃区间是否重叠
GM_LOCAL gm_bool_t graph_node_is_confict(graph_node *n1, graph_node *n2)
{
    GM_PARAM_CHECK(GM_NULL == n1, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n2, GM_FALSE);

    // 检查活跃区间是否重叠
    gm_bool_t overlaps = !(n1->end_pos < n2->start_pos ||
                           n2->end_pos < n1->start_pos);

    return overlaps && n1 != n2;
}


GM_LOCAL gm_bool_t func_alloc_build_graph(func_alloc *f)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);

    gm_char_t *key = GM_NULL;
    var_info *var = GM_NULL;
    graph_node *node = GM_NULL;
    graph_node *p = GM_NULL;
    gm_hashtable_iterator_t *iter = GM_NULL;

    iter = gm_hashtable_iterator_create(f->ir_func->var_table);
    if(GM_NULL == iter)
    {
        GM_DEBUG(REG_TAG, "gm_hashtable_iterator_create fail\n");
        return GM_NULL;
    }

    // 创建变量节点
    for( ; gm_hashtable_iterator_next(iter, &key, &var);)
    {
        // 只有函数内的局部变量才参与图的构建，参数变量预着色
        node = graph_node_create(var->var_name, var->var_size,
            var->first_use, var->last_use);

        graph_add_node(f->conflict_graph, node);

        // 每新增一个节点，就要尝试添加冲突边
        for(p = f->conflict_graph->node_list ; p; p = p->next_node)
        {
            // 判断活跃区间是否重叠，重叠就添加边
            if(graph_node_is_confict(p, node))
            {
                graph_add_edge(f->conflict_graph, p, node);
            }
        }
    }

    return GM_TRUE;
}



// 构建阶段：根据变量间的活跃区间是否有重叠来添加边
GM_LOCAL gm_bool_t graph_build(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    // 自定义一些节点
    graph_node *v1 = graph_node_create("v1", 4, 1, 3);
    graph_node *v2 = graph_node_create("v2", 4, 1, 3);
    graph_node *v3 = graph_node_create("v3", 8, 1, 3);
    graph_node *v4 = graph_node_create("v4", 1, 1, 3);
    graph_node *v5 = graph_node_create("v5", 2, 1, 3);

    graph_node *nodes[] = {v1, v2, v3, v4, v5};
    gm_size_t len = sizeof(nodes) / sizeof(graph_node*);

    graph_edge *edge = GM_NULL;

    for(gm_index_t i = 0; i < len; i++)
    {
        graph_add_node(g, nodes[i]);
    }

    // 以选择排序的方式构建
    for(gm_index_t i = 0; i < len; i++)
    {
        for(gm_index_t j = i + 1; j < len; j++)
        {
            // 判断活跃区间是否重叠，重叠就添加边
            if(graph_node_is_confict(nodes[i], nodes[j]))
            {
                graph_add_edge(g, nodes[i], nodes[j]);
            }
        }
    }

    return GM_TRUE;
}

// 移除某个节点
GM_LOCAL gm_bool_t graph_remove_node(graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    // 减少所有邻居的度数，边数可以保留不变，用is_removed标志
    graph_edge *edge = GM_NULL;
    graph_node *neighbor = GM_NULL;
    for(edge = n->next_edge; edge; edge = edge->next_edge)
    {
        neighbor = edge->to;
        if(neighbor && GM_FALSE == neighbor->is_removed)
        {
            neighbor->degree--; // 邻居减少度数
            n->degree--;        // 自己也需要减少度数
        }
    }

    // 标记自己被移除
    n->is_removed = GM_TRUE;

    return GM_TRUE;
}


// 简化阶段：反复移除度数小于color的节点
GM_LOCAL gm_bool_t graph_simplify(func_alloc *f, gm_size_t color)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);

    graph_node *node = GM_NULL;
    gm_bool_t status = GM_TRUE;

    // 反复移除
    for(; status;)
    {
        status = GM_FALSE;
        for(node = f->conflict_graph->node_list; node; node = node->next_node)
        {
            if(GM_FALSE == node->is_removed &&
                GM_FALSE == node->is_precolored &&
                node->degree < color &&
                node->color == VIRTUAL_REG_NULL)
            {
                // 移除这个节点
                status = graph_remove_node(node);
                if(status)
                {
                    // 压入简化栈中
                    gm_stack_push(f->simplify_stack, node);
                    break;  // 退出循环，重新扫描，图的结构改变了
                }
            }
        }
    }
    return GM_TRUE;
}

// 当没有度数小于color的节点时，选择要溢出的节点
GM_LOCAL graph_node* graph_select_spill_node(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_NULL);

    gm_float_t score = 0;
    gm_float_t best_score = 0;
    graph_node *spill_node = GM_NULL;

    for(graph_node *n = g->node_list; n; n = n->next_node)
    {
        if(GM_FALSE == n->is_removed && GM_FALSE == n->is_precolored)
        {
            // 启发式选择：使用频率少，度数大的
            score = n->degree / (n->end_pos - n->start_pos);
            if(score > best_score)
            {
                best_score = score;
                spill_node = n;
            }
        }
    }

    return spill_node;
}


// 创建溢出节点
GM_LOCAL spill_node* func_alloc_create_spill_node(func_alloc *f, graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == n, GM_NULL);

    spill_node *spill = GM_NULL;
    spill = (spill_node*)regs_pool_alloc(sizeof(spill_node));
    if(GM_NULL == spill)
    {
        GM_DEBUG(REG_TAG, "n regs_pool_alloc fail\n");
        return GM_NULL;
    }

    spill->node = n;
    spill->name = n->var_name;
    spill->var_size = n->var_size;
    spill->alignment = n->alignment;
    spill->stack_offset = 0;

    return spill;
}

// 溢出节点
GM_LOCAL gm_bool_t func_alloc_handle_spill_node(func_alloc *f, graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    spill_node *spill = GM_NULL;

    // 移出溢出的节点
    n->is_spilled = GM_TRUE;
    graph_remove_node(n);

    spill = func_alloc_create_spill_node(f, n);
    if(GM_NULL == spill)
    {
        GM_DEBUG(REG_TAG, "func_alloc_create_spill_node fail\n");
        return GM_FALSE;
    }


    // 分配栈空间
    f->spill_area_size += n->var_size;

    // 插入溢出节点
    spill->next = f->spill_list;
    f->spill_list = spill;
    f->num_spill++;

    return GM_TRUE;
}


// 给单个节点分配颜色
GM_LOCAL gm_bool_t graph_assign_color_to_node(func_alloc *f, graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    graph_edge *edge = GM_NULL;
    graph_node *neighbor = GM_NULL;
    gm_size_t available_color  = 0;
    gm_size_t k = f->conflict_graph->num_colors;

    // 1、收集邻居使用过的颜色
    gm_bool_t used_color[VIRTUAL_REG_GEN_NUM] = {GM_FALSE};

    for(edge = n->next_edge; edge; edge = edge->next_edge)
    {
        neighbor = edge->to;

        // 只考虑已经着色且不是溢出节点的邻居
        if(GM_FALSE == neighbor->is_spilled &&
            VIRTUAL_REG_NULL != neighbor->color &&
            neighbor->color - VIRTUAL_REG_GEN_START < k)
        {
            used_color[neighbor->color - VIRTUAL_REG_GEN_START] = GM_TRUE;
            GM_DEBUG(REG_TAG, "neighbor %s use color %d\n",
               neighbor->var_name , neighbor->color);
        }
    }

    // 2、查找第一个可用的颜色
    available_color = k;
    for(gm_size_t color = 0; color < k; color++)
    {
        if(GM_FALSE == used_color[color])
        {
            available_color = color;
            break;
        }
    }

    // 3、分配颜色
    if(available_color >= k)
    {
        GM_DEBUG(REG_TAG, "No available color for node %s\n", n->var_name);
        return GM_FALSE;
    }

    n->color = available_color + VIRTUAL_REG_GEN_START;

    return GM_TRUE;
}

// 着色阶段：分配寄存器
GM_LOCAL gm_bool_t graph_color_with_register(func_alloc *f)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);

    graph_node *n = GM_NULL;
    gm_bool_t status = GM_FALSE;

    // 不断从栈中取出节点进行着色
    for(; GM_FALSE == gm_stack_is_empty(f->simplify_stack); )
    {
        n = gm_stack_pop(f->simplify_stack);
        if(GM_NULL == n)
        {
            GM_DEBUG(REG_TAG, "gm_stack_pop fail\n");
            return GM_FALSE;
        }

        // 恢复原样，因为被弹出来了
        n->is_removed = GM_FALSE;

        // 分配寄存器
        status = graph_assign_color_to_node(f, n);
        if(GM_FALSE == status)
        {
            // 着色失败，需要溢出
            func_alloc_handle_spill_node(f, n);
        }
    }

    return GM_TRUE;
}

// 着色算法主流程
GM_LOCAL gm_bool_t graph_color_main(func_alloc *f)
{
    GM_PARAM_CHECK(GM_NULL == f, GM_FALSE);

    gm_bool_t all_removed = GM_TRUE;
    graph_node *n = GM_NULL;
    graph_node *spill_node = GM_NULL;

    for( ;1; )
    {
        // 1、简化图
        graph_simplify(f, f->num_gen_regs);

        all_removed = GM_TRUE;

        // 2、检查所有节点是否已经处理
        for(n = f->conflict_graph->node_list; n; n = n->next_node)
        {
            // 存在没有处理的节点
            if(GM_FALSE == n->is_removed && GM_FALSE == n->is_precolored)
            {
                all_removed = GM_FALSE;
                break;
            }
        }

        // 3、所有节点处理完，开始着色
        if(all_removed)
        {
            graph_color_with_register(f);
            break;  // 退出完成着色
        }
        // 4、将没有处理的节点进行溢出
        else
        {
            spill_node = graph_select_spill_node(f->conflict_graph);
            if(GM_NULL == spill_node)
            {
                GM_DEBUG(REG_TAG, "graph_select_spill_node fail\n");
                return GM_FALSE;
            }

            func_alloc_handle_spill_node(f, spill_node);
        }
    }

    return GM_TRUE;
}

// 打印冲突图
GM_LOCAL gm_bool_t graph_print(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    graph_node *from = GM_NULL;
    graph_node *to = GM_NULL;
    graph_edge *edge = GM_NULL;

    GM_PRINTF("***************conflict graph print*************\n");
    GM_PRINTF("nodes = %d, edges = %d\n", g->num_nodes, g->num_edges);
    GM_PRINTF("from        to\n");
    for(from = g->node_list; from; from = from->next_node)
    {
        GM_PRINTF("%s  ", from->var_name);
        for(edge = from->next_edge; edge; edge = edge->next_edge)
        {
            GM_PRINTF("  %s", edge->to->var_name);
        }
        GM_PRINTF("\n");
    }

    GM_PRINTF("************************************************\n");

    return GM_TRUE;
}

// 打印寄存器分配结果
GM_LOCAL gm_bool_t register_alloc_print(register_alloc_t *r)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);

    func_alloc *f = GM_NULL;
    graph_node *n = GM_NULL;
    gm_list_t *pos = GM_NULL;

    GM_PRINTF("*********virtual register alloc result********\n");
    gm_list_for_each(pos, &r->func_result->list)
    {
        f = gm_list_entry(pos, func_alloc, list);
        if(GM_NULL == f)
        {
            GM_DEBUG(REG_TAG, "gm_list_entry fail\n");
            return GM_FALSE;
        }
        GM_PRINTF("func:%s\n", f->func_name);
        GM_PRINTF("name<start:end>\t size\t reg\n");
        for(n = f->conflict_graph->node_list; n; n = n->next_node)
        {
            if(n->is_spilled)
            {
                GM_PRINTF("%s<%d:%d>\t\t%d\t spill\n",n->var_name,
                    n->start_pos, n->end_pos, n->var_size);
            }
            else
            {
                GM_PRINTF("%s<%d:%d>\t\t%d\t%s\n",n->var_name,
                    n->start_pos, n->end_pos, n->var_size, r->regs_name[n->color]);
            }
        }
    }

    return GM_TRUE;
}


// 应用分配结果到IR
GM_PUBLIC gm_bool_t register_alloc_apply_ir(register_alloc_t *r)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);


    return GM_TRUE;
}


// 收集变量


// 寄存器分配主流程
GM_PUBLIC gm_bool_t register_alloc_start()
{
    GM_PARAM_CHECK(GM_NULL == g_register_alloc, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    ir_function *ir_func = GM_NULL;
    func_alloc *f = GM_NULL;
    gm_list_t *pos = GM_NULL;
    GM_DEBUG(REG_TAG, "start\n");

    gm_list_for_each(pos, &g_register_alloc->ir->moudle->func->list)
    {
        ir_func = gm_list_entry(pos, ir_function, list);
        if(GM_NULL == ir_func)
        {
            GM_DEBUG(REG_TAG, "ir_func gm_list_entry fail\n");
            return GM_FALSE;
        }
        // f = func_alloc_create("main", VIRTUAL_REG_GEN_NUM, VIRTUAL_REG_ARG_NUM);
        f = func_alloc_create(ir_func->func_name, 4, VIRTUAL_REG_ARG_NUM);
        f->ir_func = ir_func;

        // 1、构建冲突图
        status = func_alloc_build_graph(f);
        if(GM_FALSE == status)
        {
            GM_DEBUG(REG_TAG, "func_alloc_build_graph fail\n");
            return GM_FALSE;
        }

        // 2、打印冲突图
        graph_print(f->conflict_graph);

        // 3、开始分配寄存器
        status = graph_color_main(f);
        if(GM_FALSE == status)
        {
            GM_DEBUG(REG_TAG, "graph_color_main fail\n");
            return GM_FALSE;
        }

        func_alloc_add(g_register_alloc, f);
    }

    register_alloc_print(g_register_alloc);

    // 4、应用分配结果到IR
    // register_alloc_apply_ir(g_register_alloc);

    GM_DEBUG(REG_TAG, "finish\n");

    return GM_TRUE;
}

// 创建寄存器分配上下文
GM_PUBLIC register_alloc_t* register_alloc_init(ir_context_t *ir)
{
    GM_PARAM_CHECK(GM_NULL == ir, GM_NULL);

    func_alloc *f = GM_NULL;

    if(g_register_alloc)
    {
        return g_register_alloc;
    }

    g_register_alloc = (register_alloc_t*)GM_MALLOC(sizeof(register_alloc_t));
    if(GM_NULL == g_register_alloc)
    {
        GM_DEBUG(REG_TAG, "g_register_alloc GM_MALLOC failn");
        return GM_NULL;
    }

    g_register_alloc->reg_pool = gm_region_create(REGION_SIZE);
    if(GM_NULL == g_register_alloc->reg_pool)
    {
        GM_DEBUG(REG_TAG, "gm_region_create fail\n");
        GM_FREE(g_register_alloc);
        return GM_NULL;
    }

    g_register_alloc->ir = ir;

    g_register_alloc->num_func = 0;
    g_register_alloc->func_result = (func_alloc*)regs_pool_alloc(sizeof(func_alloc));
    GM_MEMSET((gm_void_t*)g_register_alloc->func_result, 0, sizeof(func_alloc));

    gm_list_init(&g_register_alloc->func_result->list);

    g_register_alloc->num_gen_regs = VIRTUAL_REG_GEN_NUM;
    g_register_alloc->num_arg_regs = VIRTUAL_REG_ARG_NUM;

    g_register_alloc->regs_name = g_virtual_regs_name;

    g_register_alloc->frame_ptr = REG_FRAME_PTR_NAME;
    g_register_alloc->stack_ptr = REG_STACK_PTR_NAME;
    g_register_alloc->return_ptr =REG_RETURN_PTR_NAME;

    return g_register_alloc;
}

// 销毁寄存器分配上下文
GM_PUBLIC gm_bool_t register_alloc_destroy(register_alloc_t *r)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);

    gm_region_destroy(r->reg_pool);
    GM_FREE(r);
    r = GM_NULL;

    return GM_TRUE;
}

