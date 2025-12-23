#ifndef __GM_REGION_H__
#define __GM_REGION_H__

#include "gm_utils.h"

#define REGION_SIZE         4096
#define ALIGN_8_SIZE(size)  ((size | 7) & ~7)


typedef struct region_node
{
    gm_size_t used;
    gm_size_t size;
    gm_void_t *memory;
    struct region_node *next;
}gm_region_node_t;

// 区域分配器结构
typedef struct region
{
    gm_region_node_t *first;
    gm_region_node_t *current;
    gm_size_t region_size;
    gm_size_t total_num;
    gm_size_t total_size;
}gm_region_t;



GM_PUBLIC gm_region_t* gm_region_create(gm_size_t size);

GM_PUBLIC gm_void_t* gm_region_alloc(gm_region_t *region, gm_size_t size);

GM_PUBLIC gm_bool_t gm_region_destroy(gm_region_t *region);



gm_int32_t gm_debug_region(void);

#endif /* __GM_REGION_H__ */
