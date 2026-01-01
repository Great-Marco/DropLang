/**********************************************************
 * 文件名称: graph_color.c
 * 文件功能: 图的着色算法的具体实现
 * 
 * 【实现概述】
 * 1. 生成的每个中间代码函数对应一个冲突图，需要执行一次图的着色算法
 * 2. 由图的着色算法结构体管理所有的函数分配结果
 * 3. 对溢出的节点进行标记，由下一个编译阶段处理
 * 
 * 【核心算法】
 * 1. 具体看 graph_color_run() 的注释
 * 
 * 【性能考虑】
 * 1. 冲突图和节点的内存申请采用内存池
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#include "register_alloc.h"

// 从区域分配器中申请内存
GM_LOCAL gm_void_t* graph_color_alloc(graph_color_t *gc, gm_size_t size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_NULL);

    return gm_region_alloc(gc->pool, size);
}

// 创建冲突图
GM_LOCAL graph_t* graph_create(graph_color_t *gc, gm_size_t colors)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_NULL);

    graph_t *g = (graph_t*)graph_color_alloc(gc, sizeof(graph_t));
    if(!g)
    {
        GM_DEBUG(GRAPH_TAG, "g graph_color_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)g, 0, sizeof(graph_t));

    g->num_colors = colors;

    return g;
}

// 创建单个函数分配结果
GM_LOCAL func_alloc_t* func_alloc_create(graph_color_t *gc,
    gm_char_t *func_name, gm_size_t num_gen_regs, gm_size_t num_arg_regs)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == func_name, GM_NULL);

    func_alloc_t *fa = (func_alloc_t*)graph_color_alloc(gc, sizeof(func_alloc_t));
    if(!fa)
    {
        GM_DEBUG(GRAPH_TAG, "fa graph_color_alloc fail\n");
        return GM_NULL;
    }

    fa->conflict_graph = graph_create(gc, num_gen_regs);
    if(!fa->conflict_graph)
    {
        GM_DEBUG(GRAPH_TAG, "graph_create fail\n");
        return GM_NULL;
    }

    fa->simplify_stack = gm_stack_create(SIMPLIFY_STACK_SIZE);
    if(!fa->simplify_stack)
    {
        GM_DEBUG(GRAPH_TAG, "gm_stack_create fail\n");
        return GM_NULL;
    }

    gm_list_init(&fa->list);
    fa->func_name = func_name;
    fa->num_arg_regs = num_arg_regs;
    fa->num_gen_regs = num_gen_regs;

    fa->stack_frame_size = 0;
    fa->saved_regs_size = 0;
    fa->spill_area_size = 0;
    fa->params_area_size = 0;

    fa->spill_list = GM_NULL;
    fa->num_spill = 0;

    return fa;
}

// 添加单个函数分配结果
GM_LOCAL gm_bool_t func_alloc_add(graph_color_t *gc, func_alloc_t *fa)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);

    gm_list_insert_tail(&gc->func_result->list, &fa->list);
    gc->num_func++;

    return GM_TRUE;
}

// 创建冲突图的节点
GM_LOCAL graph_node_t* graph_node_create(graph_color_t *gc,
    gm_char_t *var_name, gm_size_t var_size,
    gm_size_t start_pos, gm_size_t end_pos)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == var_name, GM_NULL);

    graph_node_t *n = GM_NULL;
    n = (graph_node_t*)graph_color_alloc(gc, sizeof(graph_node_t));
    if(!n)
    {
        GM_DEBUG(GRAPH_TAG, "n graph_color_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)n, 0, sizeof(graph_node_t));

    n->var_name = var_name;
    n->var_size = var_size;
    n->start_pos = start_pos;
    n->end_pos = end_pos;
    n->color = VIRTUAL_REG_NULL;

    return n;
}

// 把节点加入到冲突图中
GM_LOCAL gm_bool_t graph_add_node(graph_t *g, graph_node_t *n)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == g, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    g->num_nodes++;
    n->next_node = g->node_list;
    g->node_list = n;

    return GM_TRUE;
}

// 添加冲突图的边
GM_LOCAL gm_bool_t graph_add_edge(graph_color_t *gc, graph_t *g,
    graph_node_t *n1, graph_node_t *n2)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == g, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n1, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n2, GM_FALSE);

    graph_edge_t *edge1_to_2 = GM_NULL;
    edge1_to_2 = (graph_edge_t*)graph_color_alloc(gc, sizeof(graph_edge_t));
    if(!edge1_to_2)
    {
        GM_DEBUG(GRAPH_TAG, "edge1_to_2 graph_color_alloc fail\n");
        return GM_FALSE;
    }

    graph_edge_t *edge2_to_1 = GM_NULL;
    edge2_to_1 = (graph_edge_t*)graph_color_alloc(gc, sizeof(graph_edge_t));
    if(!edge2_to_1)
    {
        GM_DEBUG(GRAPH_TAG, "edge2_to_1 graph_color_alloc fail\n");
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
GM_LOCAL gm_bool_t graph_node_is_confict(graph_node_t *n1, graph_node_t *n2)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == n1, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n2, GM_FALSE);

    // 检查活跃区间是否重叠
    gm_bool_t overlaps = !(n1->end_pos < n2->start_pos ||
                           n2->end_pos < n1->start_pos);

    // 相同的节点判断为真
    return overlaps && n1 != n2;
}

// 从中间代码的函数结果中构建冲突图
GM_LOCAL gm_bool_t func_alloc_build_graph(graph_color_t *gc,
    func_alloc_t *fa)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);

    gm_hashtable_iterator_t *iter = GM_NULL;
    iter = gm_hashtable_iterator_create(fa->ir_func->var_table);
    if(!iter)
    {
        GM_DEBUG(GRAPH_TAG, "gm_hashtable_iterator_create fail\n");
        return GM_NULL;
    }

    var_info *var = GM_NULL;
    gm_char_t *key = GM_NULL;
    graph_node_t *p = GM_NULL;
    graph_node_t *node = GM_NULL;

    // 创建变量节点
    while(gm_hashtable_iterator_next(iter, &key, &var))
    {
        // 只有函数内的局部变量才参与图的构建，参数变量预着色
        node = graph_node_create(gc, var->var_name, var->var_size,
            var->first_use, var->last_use);

        graph_add_node(fa->conflict_graph, node);

        // 每新增一个节点，就要尝试添加冲突边
        for(p = fa->conflict_graph->node_list ; p; p = p->next_node)
        {
            // 判断活跃区间是否重叠，重叠就添加边
            if(graph_node_is_confict(p, node))
            {
                graph_add_edge(gc, fa->conflict_graph, p, node);
            }
        }
    }

    return GM_TRUE;
}

// 移除某个节点
GM_LOCAL gm_bool_t graph_remove_node(graph_node_t *n)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    // 减少所有邻居的度数，边数可以保留不变，用is_removed标志
    graph_node_t *neighbor = GM_NULL;
    for(graph_edge_t *edge = n->next_edge; edge; edge = edge->next_edge)
    {
        neighbor = edge->to;
        if(neighbor && !neighbor->is_removed)
        {
            neighbor->degree--; // 邻居减少度数
            n->degree--;        // 自己也需要减少度数
        }
    }

    // 标记自己被移除
    n->is_removed = GM_TRUE;

    return GM_TRUE;
}

// 检查冲突图的节点能否被移除
GM_LOCAL gm_bool_t graph_node_check_can_remove(graph_node_t *n, gm_size_t color)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    gm_bool_t can_remove =  !n->is_removed &&
                            !n->is_precolored &&
                            n->degree < color &&
                            n->color == VIRTUAL_REG_NULL;
    return can_remove;
}

// 简化阶段：反复移除度数小于color的节点
GM_LOCAL gm_bool_t graph_simplify(func_alloc_t *fa, gm_size_t color)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);

    graph_node_t *node = GM_NULL;
    // 反复移除
    for(gm_bool_t is_remove = GM_TRUE; is_remove;)
    {
        is_remove = GM_FALSE;
        for(node = fa->conflict_graph->node_list; node; node = node->next_node)
        {
            if(graph_node_check_can_remove(node, color))
            {
                // 移除这个节点
                is_remove = graph_remove_node(node);
                if(is_remove)
                {
                    // 压入简化栈中
                    gm_stack_push(fa->simplify_stack, node);
                    break;  // 退出循环，重新扫描，图的结构改变了
                }
            }
        }
    }

    return GM_TRUE;
}

// 当没有度数小于color的节点时，选择要溢出的节点
GM_LOCAL graph_node_t* graph_select_spill_node(graph_t *g)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == g, GM_NULL);

    gm_float_t score = 0;
    gm_float_t best_score = 0;
    graph_node_t *spill_node_t = GM_NULL;

    for(graph_node_t *n = g->node_list; n; n = n->next_node)
    {
        if(GM_FALSE == n->is_removed && GM_FALSE == n->is_precolored)
        {
            // 启发式选择：使用频率少，度数大的
            score = n->degree / (n->end_pos - n->start_pos);
            if(score > best_score)
            {
                best_score = score;
                spill_node_t = n;
            }
        }
    }

    return spill_node_t;
}

// 创建溢出节点
GM_LOCAL spill_node_t* func_alloc_create_spill_node(
    graph_color_t *gc, func_alloc_t *fa, graph_node_t *n)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n, GM_NULL);

    spill_node_t *spill = GM_NULL;
    spill = (spill_node_t*)graph_color_alloc(gc, sizeof(spill_node_t));
    if(!spill)
    {
        GM_DEBUG(GRAPH_TAG, "spill graph_color_alloc fail\n");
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
GM_LOCAL gm_bool_t func_alloc_handle_spill_node(graph_color_t *gc,
    func_alloc_t *fa, graph_node_t *n)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    // 移出溢出的节点
    n->is_spilled = GM_TRUE;
    graph_remove_node(n);

    spill_node_t *spill = func_alloc_create_spill_node(gc, fa, n);
    if(!spill)
    {
        GM_DEBUG(GRAPH_TAG, "func_alloc_create_spill_node fail\n");
        return GM_FALSE;
    }

    // 冲突节点增加溢出节点属性
    n->spill = spill;

    // 分配栈空间
    fa->spill_area_size += n->var_size;

    // 插入溢出节点
    spill->next = fa->spill_list;
    fa->spill_list = spill;
    fa->num_spill++;

    return GM_TRUE;
}

// 给单个节点分配颜色
GM_LOCAL gm_bool_t graph_assign_color_to_node(func_alloc_t *fa,
    graph_node_t *n)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    gm_size_t k = fa->conflict_graph->num_colors;

    // 1、收集邻居使用过的颜色
    gm_bool_t used_color[VIRTUAL_REG_GEN_NUM] = {GM_FALSE};
    
    graph_node_t *neighbor = GM_NULL;
    for(graph_edge_t *edge = n->next_edge; edge; edge = edge->next_edge)
    {
        neighbor = edge->to;

        // 只考虑已经着色且不是溢出节点的邻居
        if( !neighbor->is_spilled &&
            VIRTUAL_REG_NULL != neighbor->color &&
            neighbor->color - VIRTUAL_REG_GEN_START < k)
        {
            used_color[neighbor->color - VIRTUAL_REG_GEN_START] = GM_TRUE;
            GM_DEBUG(GRAPH_TAG, "neighbor %s use color %d\n",
               neighbor->var_name , neighbor->color);
        }
    }

    // 2、查找第一个可用的颜色
    gm_size_t available_color = k;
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
        GM_DEBUG(GRAPH_TAG, "No available color for node %s\n", n->var_name);
        return GM_FALSE;
    }

    n->color = available_color + VIRTUAL_REG_GEN_START;

    return GM_TRUE;
}

// 着色阶段：分配寄存器
GM_LOCAL gm_bool_t graph_color_with_register(graph_color_t *gc,
    func_alloc_t *fa)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);

    graph_node_t *n = GM_NULL;
    gm_bool_t is_success = GM_FALSE;

    // 不断从栈中取出节点进行着色
    while(!gm_stack_is_empty(fa->simplify_stack))
    {
        n = gm_stack_pop(fa->simplify_stack);
        if(!n)
        {
            GM_DEBUG(GRAPH_TAG, "gm_stack_pop fail\n");
            return GM_FALSE;
        }
        // 恢复原样，因为被弹出来了
        n->is_removed = GM_FALSE;

        // 分配寄存器
        is_success = graph_assign_color_to_node(fa, n);
        if(!is_success)
        {
            // 着色失败，需要溢出
            func_alloc_handle_spill_node(gc, fa, n);
        }
    }

    return GM_TRUE;
}

// 着色算法主流程
GM_LOCAL gm_bool_t graph_color_main(graph_color_t *gc,
    func_alloc_t *fa)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == fa, GM_FALSE);

    gm_bool_t all_removed = GM_TRUE;
    graph_node_t *n = GM_NULL;
    graph_node_t *spill_node = GM_NULL;

    while(1)
    {
        // 1、简化图
        graph_simplify(fa, fa->num_gen_regs);

        all_removed = GM_TRUE;

        // 2、检查所有节点是否已经处理
        for(n = fa->conflict_graph->node_list; n; n = n->next_node)
        {
            // 存在没有处理的节点
            if(!n->is_removed && !n->is_precolored)
            {
                all_removed = GM_FALSE;
                break;
            }
        }

        // 3、所有节点处理完，开始着色
        if(all_removed)
        {
            graph_color_with_register(gc, fa);
            break;  // 退出完成着色
        }
        // 4、将没有处理的节点进行溢出
        else
        {
            spill_node = graph_select_spill_node(fa->conflict_graph);
            if(!spill_node)
            {
                GM_DEBUG(GRAPH_TAG, "graph_select_spill_node fail\n");
                return GM_FALSE;
            }

            func_alloc_handle_spill_node(gc, fa, spill_node);
        }
    }

    return GM_TRUE;
}

// 打印冲突图
GM_LOCAL gm_bool_t graph_print(graph_t *g)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    graph_node_t *from = GM_NULL;
    graph_node_t *to = GM_NULL;
    graph_edge_t *edge = GM_NULL;

    GM_PRINTF("***************conflict graph_t print*************\n");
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

// 创建图的着色算法结构体
GM_PUBLIC graph_color_t* graph_color_create(gm_size_t num_gen_regs, 
    gm_size_t num_arg_regs, gm_size_t pool_size)
{
    graph_color_t *gc = (graph_color_t*)GM_MALLOC(sizeof(graph_color_t));
    if(!gc)
    {
        GM_DEBUG(GRAPH_TAG, "gc GM_MALLOC fail\n");
        return GM_NULL;
    }

    gc->pool = gm_region_create(pool_size);
    if(!gc->pool)
    {
        GM_DEBUG(GRAPH_TAG, "gc->pool gm_region_create fail\n");
        GM_FREE(gc);
        return GM_NULL;
    }

    gc->func_result = graph_color_alloc(gc, sizeof(func_alloc_t));
    GM_MEMSET((gm_void_t*)gc->func_result, 0, sizeof(func_alloc_t));
    gm_list_init(&gc->func_result->list);

    gc->num_func = 0;
    gc->num_gen_regs = num_arg_regs;
    gc->num_arg_regs = num_arg_regs;

    return gc;
}

// 执行图的着色算法
GM_PUBLIC gm_bool_t graph_color_run(graph_color_t* gc,
    ir_context_t *ir)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == gc, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ir, GM_FALSE);

    gm_bool_t is_success = GM_FALSE;
    ir_function *ir_func = GM_NULL;
    func_alloc_t *fa = GM_NULL;
    gm_list_t *pos = GM_NULL;

    gm_list_for_each(pos, &ir->moudle->func->list)
    {
        ir_func = gm_list_entry(pos, ir_function, list);
        if(!ir_func)
        {
            GM_DEBUG(REG_TAG, "ir_func gm_list_entry fail\n");
            return GM_FALSE;
        }

        fa = func_alloc_create(gc, ir_func->func_name,
            gc->num_gen_regs, gc->num_arg_regs);
        fa->ir_func = ir_func;

        // 1、构建冲突图
        is_success = func_alloc_build_graph(gc, fa);
        if(!is_success)
        {
            GM_DEBUG(REG_TAG, "func_alloc_build_graph fail\n");
            break;
        }

        // 2、打印冲突图
        graph_print(fa->conflict_graph);

        // 3、开始分配寄存器
        is_success = graph_color_main(gc, fa);
        if(!is_success)
        {
            GM_DEBUG(REG_TAG, "graph_color_main fail\n");
            break;
        }

        func_alloc_add(gc, fa);
    }

    return is_success;
}

// 销毁图的着色算法结构体
GM_PUBLIC gm_bool_t graph_color_destroy(graph_color_t *gc)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == gc, GM_FALSE);

    if(gc->pool) gm_region_destroy(gc->pool);
    GM_FREE(gc);

    return GM_TRUE;
}
