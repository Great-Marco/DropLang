


#include "register_alloc.h"

GM_LOCAL register_alloc_t *g_register_alloc = GM_NULL;

// 定义x86寄存器
GM_LOCAL gm_char_t* g_register_x86[] =
{
    "eax",
    "ebx",
};

GM_LOCAL graph* graph_init(gm_size_t colors)
{
    graph *g = GM_NULL;
    g = (graph*)GM_MALLOC(sizeof(graph));
    if(GM_NULL == g)
    {
        GM_DEBUG(REG_TAG, "g GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)g, 0, sizeof(graph));

    g->pool = gm_region_create(REGION_SIZE);
    if(GM_NULL == g->pool)
    {
        GM_DEBUG(REG_TAG, "g->pool gm_region create fail\n");
        GM_FREE(g);
        return GM_NULL;
    }

    g->used_color = (gm_bool_t*)gm_region_alloc(g->pool,
        sizeof(gm_bool_t) * colors);

    if(GM_NULL == g->used_color)
    {
        GM_DEBUG(REG_TAG, "g->used_color alloc fail\n");
        gm_region_destroy(g->pool);
        GM_FREE(g);
        return GM_NULL;
    }

    g->num_colors = colors;

    return g;
}

// 清空图
GM_LOCAL gm_bool_t graph_clean(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    gm_region_destroy(g->pool);

    g->pool = gm_region_create(REGION_SIZE);
    if(GM_NULL == g->pool)
    {
        GM_DEBUG(REG_TAG, "g->pool gm_region create fail\n");
        GM_FREE(g);
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)g, 0, sizeof(graph));

    return GM_TRUE;
}

// 设置图的颜色
GM_LOCAL gm_bool_t graph_set_colors(graph *g, gm_size_t colors)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    g->num_colors = colors;

    return GM_TRUE;
}

// 销毁图
GM_LOCAL gm_bool_t graph_destroy(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    if(g->pool)
    {
        gm_region_destroy(g->pool);
    }

    GM_FREE(g);
    g = GM_NULL;

    return GM_TRUE;
}


// 图的内存池分配
GM_LOCAL gm_void_t* graph_alloc(gm_size_t size)
{
    return gm_region_alloc(g_register_alloc->conflict_graph->pool, size);
}


GM_PUBLIC register_alloc_t* register_alloc_init(ir_context_t *ir)
{
    GM_PARAM_CHECK(GM_NULL == ir, GM_NULL);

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

    g_register_alloc->ir = ir;
    g_register_alloc->reigister_name = &g_register_x86;
    g_register_alloc->num_registers = sizeof(g_register_x86) / sizeof(gm_char_t*);
    g_register_alloc->conflict_graph = graph_init(g_register_alloc->num_registers);

    g_register_alloc->simplify_stack = gm_stack_create(REGION_SIZE);

    return g_register_alloc;
}

GM_PUBLIC gm_bool_t register_alloc_destroy(register_alloc_t *r)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);

    graph_destroy(r->conflict_graph);
    gm_stack_destroy(r->simplify_stack);

    r = GM_NULL;

    return GM_TRUE;
}


// 创建冲突图的节点
GM_LOCAL graph_node* graph_node_create(gm_char_t *var_name,
    gm_size_t start_pos, gm_size_t end_pos)
{
    GM_PARAM_CHECK(GM_NULL == var_name, GM_NULL);

    graph_node *n = GM_NULL;
    n = (graph_node*)graph_alloc(sizeof(graph_node));
    if(GM_NULL == n)
    {
        GM_DEBUG(REG_TAG, "n graph_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)n, 0, sizeof(graph_node));

    n->var_name = var_name;
    n->start_pos = start_pos;
    n->end_pos = end_pos;
    n->color = NO_REGISTER_ALLOC;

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
    edge1_to_2 = (graph_edge*)graph_alloc(sizeof(graph_edge));
    if(GM_NULL == edge1_to_2)
    {
        GM_DEBUG(REG_TAG, "e graph_alloc fail\n");
        return GM_FALSE;
    }

    edge2_to_1 = (graph_edge*)graph_alloc(sizeof(graph_edge));
    if(GM_NULL == edge2_to_1)
    {
        GM_DEBUG(REG_TAG, "e graph_alloc fail\n");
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

    return overlaps;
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


// 构建阶段：根据变量间的活跃区间是否有重叠来添加边
GM_LOCAL gm_bool_t graph_build(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    // 自定义一些节点
    graph_node *v1 = graph_node_create("v1", 1, 3);
    graph_node *v2 = graph_node_create("v2", 2, 4);
    graph_node *v3 = graph_node_create("v3", 5, 6);
    graph_node *v4 = graph_node_create("v4", 5, 6);
    graph_node *v5 = graph_node_create("v5", 7, 9);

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
GM_LOCAL gm_bool_t graph_simplify(register_alloc_t *r, gm_size_t color)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);

    graph_node *node = GM_NULL;
    gm_bool_t status = GM_TRUE;

    // 反复移除
    for(; status;)
    {
        status = GM_FALSE;
        for(node = r->conflict_graph->node_list; node; node = node->next_node)
        {
            if(GM_FALSE == node->is_removed &&
                GM_FALSE == node->is_precolored &&
                GM_FALSE == node->degree < color)
            {
                // 移除这个节点
                status = graph_remove_node(node);
                if(status)
                {
                    // 压入简化栈中
                    gm_stack_push(r->simplify_stack, node);
                    break;  // 退出循环，重新扫描，图的结构改变了
                }
            }
        }
    }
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


// 溢出节点
GM_LOCAL gm_bool_t graph_spill_node(register_alloc_t *r, graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);


    // 溢出的节点标记为移除了
    n->is_removed = GM_TRUE;


    // 分配栈空间

    return GM_TRUE;
}

// 清空寄存器使用情况数组
GM_LOCAL gm_bool_t graph_clear_used_color(graph *g)
{
    GM_PARAM_CHECK(GM_NULL == g, GM_FALSE);

    GM_MEMSET((gm_void_t*)g->used_color, 0, sizeof(gm_bool_t) * g->num_colors);

    return GM_TRUE;
}

// 给单个节点分配颜色
GM_LOCAL gm_bool_t graph_assign_color_to_node(register_alloc_t *r, 
    graph_node *n)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);

    graph_edge *edge = GM_NULL;
    graph_node *neighbor = GM_NULL;
    gm_size_t available_color  = 0;
    gm_size_t k = r->conflict_graph->num_colors;
    gm_bool_t *used_color = r->conflict_graph->used_color;

    // 1、收集邻居使用过的颜色
    graph_clear_used_color(r->conflict_graph);

    for(edge = n->next_edge; edge; edge = edge->next_edge)
    {
        neighbor = edge->to;

        // 只考虑已经着色且不是溢出节点的邻居
        if(GM_FALSE == neighbor->is_spilled &&
            NO_REGISTER_ALLOC != neighbor->color &&
            neighbor->color < k)
        {
            used_color[neighbor->color] = GM_TRUE;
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

    n->color = available_color;

    return GM_TRUE;
}

// 着色阶段：分配寄存器
GM_LOCAL gm_bool_t graph_color_with_register(register_alloc_t *r)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);

    graph_node *n = GM_NULL;
    gm_bool_t status = GM_FALSE;

    // 不断从栈中取出节点进行着色
    for(; gm_stack_is_empty(r->simplify_stack); )
    {
        n = gm_stack_pop(r->simplify_stack);
        if(GM_NULL == n)
        {
            GM_DEBUG(REG_TAG, "gm_stack_pop fail\n");
            return GM_FALSE;
        }

        // 恢复原样，因为被弹出来了
        n->is_removed = GM_FALSE;

        // 分配寄存器
        status = graph_assign_color_to_node(r, n);
        if(GM_FALSE == status)
        {
            // 着色失败，需要溢出
            graph_spill_node(r, n);
        }
    }

    return GM_TRUE;
}

// 着色算法主流程
GM_LOCAL gm_bool_t graph_color_main(register_alloc_t *r)
{
    GM_PARAM_CHECK(GM_NULL == r, GM_FALSE);

    gm_bool_t all_removed = GM_TRUE;
    graph_node *n = GM_NULL;
    graph_node *spill_node = GM_NULL;

    for( ;1; )
    {
        // 1、简化图
        graph_simplify(r, r->num_registers);

        all_removed = GM_TRUE;

        // 2、检查所有节点是否已经处理
        for(n = r->conflict_graph->node_list; n; n = n->next_node)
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
            graph_color_with_register(r);
            break;  // 退出完成着色
        }
        // 4、将没有处理的节点进行溢出
        else
        {
            spill_node = graph_select_spill_node(r->conflict_graph);
            if(GM_NULL == spill_node)
            {
                GM_DEBUG(REG_TAG, "graph_select_spill_node fail\n");
                return GM_FALSE;
            }

            graph_spill_node(r, spill_node);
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


// 寄存器分配主流程
GM_PUBLIC gm_bool_t register_alloc_start()
{
    GM_PARAM_CHECK(GM_NULL == g_register_alloc, GM_FALSE);

    gm_bool_t status = GM_FALSE;

    GM_DEBUG(REG_TAG, "start\n");

    // 1、构建冲突图
    status = graph_build(g_register_alloc->conflict_graph);
    if(GM_FALSE == status)
    {
        GM_DEBUG(REG_TAG, "graph_build fail\n");
        return GM_FALSE;
    }

    // 2、打印冲突图
    graph_print(g_register_alloc->conflict_graph);

    // 3、开始分配寄存器
    status = graph_color_main(g_register_alloc);
    if(GM_FALSE == status)
    {
        GM_DEBUG(REG_TAG, "graph_color_main fail\n");
        return GM_FALSE;
    }

    // 4、应用分配结果到IR
    register_alloc_apply_ir(g_register_alloc);

    GM_DEBUG(REG_TAG, "finish\n");

    return GM_TRUE;
}

