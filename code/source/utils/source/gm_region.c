/**********************************************************
 * 文件名称: gm_region.c
 * 文件功能: 区域分配器的具体实现
 * 
 * 【实现概述】
 * 1. 一个数组空间作为一个节点，采用链表连接，当前节点空间用完后
 * 分配下一个节点，每个节点的空间是固定的
 * 
 * 【核心算法】
 * 1. 先申请一块大内存，然后需要分配内存时，直接划分出对应的大小，
 * 地址直接做加法偏移，速度很快，动态扩展，特性是单独分配，统一释放，
 * 适合频繁申请小内存情况
 * 
 * 【性能考虑】
 * 1. 会有一定的内存碎片，取决于需要分配的最大空间
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月27日
 * 版本: v1.0
 ***********************************************************/


#include "gm_region.h"

// 区域分配器节点创建
GM_LOCAL gm_region_node_t* gm_region_node_create(gm_size_t size)
{
    gm_size_t align_size = ALIGN_8_SIZE(size);

    gm_region_node_t *p = (gm_region_node_t*)GM_MALLOC(sizeof(gm_region_node_t));
    if(GM_NULL == p)
    {
        GM_DEBUG(UTILS_TAG, "p GM_MALLOC fail\n");
        return GM_FALSE;
    }

    p->memory = (gm_void_t*)GM_MALLOC(align_size);
    if(GM_NULL == p->memory)
    {
        GM_DEBUG(UTILS_TAG, "p->memory GM_MALLOC fail\n");
        GM_FREE(p);
        return GM_FALSE;
    }

    p->used = 0;
    p->size = align_size;
    p->next = GM_NULL;

    return p;
}

// 创建区域分配器
GM_PUBLIC gm_region_t* gm_region_create(gm_size_t size)
{
    gm_region_t *region = (gm_region_t*)GM_MALLOC(sizeof(gm_region_t));
    if(GM_NULL == region)
    {
        GM_DEBUG(UTILS_TAG, "region GM_MALLOC fail\n");
        return GM_NULL;
    }

    // 创建时，只有一个节点
    region->first = gm_region_node_create(size);
    if(GM_NULL == region->first)
    {
        GM_DEBUG(UTILS_TAG, "region->first gm_region_node_create fail\n");
        return GM_FALSE;
    }

    region->current = region->first;
    region->region_size = size;
    region->total_num = 1;
    region->total_size = region->first->size;

    return region;
}

// 从区域分配器中申请内存
GM_PUBLIC gm_void_t* gm_region_alloc(gm_region_t *region, gm_size_t size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == region, GM_NULL);

    gm_region_node_t *p = GM_NULL;
    if(region->current->size - region->current->used < size)
    {
        GM_DEBUG(UTILS_TAG, "try gm_region_node_create\n");
        p = gm_region_node_create(region->region_size);
        if(GM_NULL == p)
        {
            GM_DEBUG(UTILS_TAG, "p gm_region_node_create fail\n");
            return GM_NULL;
        }

        p->next = region->current;
        region->current = p;

        region->total_num++;
        region->total_size += p->size;

        p->used = size;

        return p->memory;
    }
    p = region->current;
    p->used += size;
    return (gm_uint8_t*)p->memory + p->used - size;

}

// 销毁区域分配器
GM_PUBLIC gm_bool_t gm_region_destroy(gm_region_t *region)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == region, GM_FALSE);

    gm_region_node_t *p_next = GM_NULL;
    for(gm_region_node_t *p = region->first; p; p = p_next)
    {
        p_next = p->next;
        if(p->memory)
        {
            GM_FREE(p->memory);
        }
        GM_FREE(p);
    }

    GM_FREE(region);
    region = GM_NULL;

    return GM_TRUE;
}



gm_int32_t gm_debug_region(void)
{
    GM_DEBUG(UTILS_TAG, "start\n");


    gm_region_t *region = GM_NULL;
    gm_uint8_t *tmp;
    gm_size_t tmp_size = 200;

    region = gm_region_create(REGION_SIZE);

    for(int i = 0; i < 100; i++)
    {
        tmp = gm_region_alloc(region, tmp_size);
        if(GM_NULL == tmp)
        {
            GM_DEBUG(UTILS_TAG, "tmp gm_region_alloc fail\n");
            break;
        }

        GM_MEMSET(tmp, 'X', tmp_size);
        GM_DEBUG(UTILS_TAG, "tmp gm_region_alloc success, i = %d\n", i);
    }


    gm_region_destroy(region);


    GM_DEBUG(UTILS_TAG, "finish\n");

    return 0;
}
