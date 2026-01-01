/**********************************************************
 * 文件名称: gm_stack.c
 * 文件功能: 通用栈的具体实现
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 对于栈的深度比较小的，可以降低内存池大小，同时考虑对象池
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/


#include "gm_stack.h"

// 通用栈节点创建
GM_LOCAL gm_stack_node_t* gm_stack_node_create(gm_stack_t *stack, gm_void_t *data)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == data, GM_NULL);

    gm_stack_node_t *n = GM_NULL;
    n = (gm_stack_node_t*)gm_region_alloc(stack->pool, sizeof(gm_stack_node_t));
    if(GM_NULL == n)
    {
        GM_DEBUG(UTILS_TAG, "n gm_region_alloc fail\n");
        return GM_NULL;
    }

    n->data = data;
    n->next = GM_NULL;

    return n;
}

// 创建通用栈
GM_PUBLIC gm_stack_t* gm_stack_create(gm_size_t size)
{
    gm_stack_t *stack = GM_NULL;
    stack = (gm_stack_t*)GM_MALLOC(sizeof(gm_stack_t));
    if(GM_NULL == stack)
    {
        GM_DEBUG(UTILS_TAG, "stack GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)stack, 0, sizeof(gm_stack_t));

    stack->pool = gm_region_create(size);
    if(GM_NULL == stack->pool)
    {
        GM_DEBUG(UTILS_TAG, "stack->pool gm_region_create fail\n");
        GM_FREE(stack);
        return GM_NULL;
    }

    return stack;
}

// 压栈，注意数据不能为空
GM_PUBLIC gm_bool_t gm_stack_push(gm_stack_t *stack, gm_void_t *data)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == data, GM_FALSE);

    gm_stack_node_t *node = gm_stack_node_create(stack, data);
    if(GM_NULL == node)
    {
        GM_DEBUG(UTILS_TAG, "node gm_stack_node_create fail\n");
        return GM_FALSE;
    }

    if(stack->nums > 0)
    {
        node->next = stack->top;
        stack->top = node;
    }
    else
    {
        stack->top = node;
        stack->base = node;
    }

    stack->nums++;

    return GM_TRUE;
}

// 出栈
GM_PUBLIC gm_void_t* gm_stack_pop(gm_stack_t *stack)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_NULL);

    if(0 == stack->nums)
    {
        return GM_NULL;
    }

    gm_stack_node_t *tmp = stack->top;
    stack->nums--;

    if(0 == stack->nums)
    {
        stack->base = GM_NULL;
        stack->top = GM_NULL;
    }
    else if(1 == stack->nums)
    {
        stack->top = stack->base;
    }
    else
    {
        stack->top = stack->top->next;
    }

    return tmp->data;
}

// 取顶
GM_PUBLIC gm_void_t* gm_stack_get_top(gm_stack_t *stack)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_NULL);

    return stack->top->data;
}

// 销毁
GM_PUBLIC gm_bool_t gm_stack_destroy(gm_stack_t *stack)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_FALSE);

    gm_region_destroy(stack->pool);
    GM_FREE(stack);
    stack = GM_NULL;

    return GM_TRUE;
}

// 判空
GM_PUBLIC gm_bool_t gm_stack_is_empty(gm_stack_t *stack)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_TRUE);

    return (0 == stack->nums);
}


GM_LOCAL gm_bool_t gm_stack_print_for_debug(gm_stack_t *stack)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == stack, GM_FALSE);

    gm_stack_node_t *n = GM_NULL;
    GM_PRINTF("stack show from up to down:\n");
    gm_char_t *data = GM_NULL;
    for( n = stack->top; n; n = n->next)
    {
        data = (gm_char_t*)n->data;
        GM_PRINTF("%c ", *data);
    }

    GM_PRINTF("\n");

    return GM_TRUE;
}


gm_bool_t gm_debug_stack(gm_void_t)
{
    GM_DEBUG(UTILS_TAG, "start\n");

    gm_stack_t *stack = GM_NULL;
    stack = gm_stack_create(REGION_SIZE);
    if(GM_NULL == stack)
    {
        GM_DEBUG(UTILS_TAG, "gm_stack_create fail\n");
        return GM_FALSE;
    }

    gm_index_t i = 0;
    gm_char_t array[5] = {0};

    for(gm_index_t i = 0; i < 5; i++)
    {
        array[i] = '0'+ i;
        gm_stack_push(stack, &array[i]);
    }

    gm_stack_print_for_debug(stack);

    gm_stack_pop(stack);

    gm_stack_print_for_debug(stack);

    gm_index_t num = stack->nums;
    for(i = 0; i < num; i++)
    {
        gm_stack_pop(stack);
    }

    gm_stack_print_for_debug(stack);

    for(i = 0; i < 3; i++)
    {
        array[i] = '0'+ i;
        gm_stack_push(stack, &array[i]);
    }

    gm_stack_print_for_debug(stack);

    gm_stack_destroy(stack);

    GM_DEBUG(UTILS_TAG, "finish\n");

    return 0;
}
