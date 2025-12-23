#ifndef __GM_STACK_H__
#define __GM_STACK_H__

#include "gm_utils.h"
#include "gm_region.h"


typedef struct stack_node
{
    gm_void_t *data;
    struct stack_node *next;
} gm_stack_node_t;


typedef struct stack
{
    gm_size_t nums;
    gm_stack_node_t *top;
    gm_stack_node_t *base;

    gm_region_t *pool;
} gm_stack_t;



GM_PUBLIC gm_stack_t* gm_stack_create(gm_size_t size);
GM_PUBLIC gm_bool_t gm_stack_push(gm_stack_t *stack, gm_void_t *data);
GM_PUBLIC gm_void_t* gm_stack_pop(gm_stack_t *stack);
GM_PUBLIC gm_void_t* gm_stack_get_top(gm_stack_t *stack);
GM_PUBLIC gm_bool_t gm_stack_is_empty(gm_stack_t *stack);
GM_PUBLIC gm_bool_t gm_stack_destroy(gm_stack_t *stack);


gm_bool_t gm_debug_stack(gm_void_t);



#endif /* __GM_STACK_H__ */
