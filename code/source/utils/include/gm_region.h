/*************************************************************
 * 文件名称: gm_region.h
 * 文件功能: 定义区域分配器的公共接口
 * 
 * 【模块概述】
 * 提供一个对外操作的内存池接口
 * 
 * 【使用说明】
 * 1. 初始化后直接使用，使用完后要销毁
 * 2. 每次申请的内存空间大小可以不同
 * 
 * 【注意事项】
 * 1. 使用内存池分配内存后，不需要释放原来的内存，由内存池统一释放
 * 2. 每次申请的内存空间不能超过缓冲区大小
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __GM_REGION_H__
#define __GM_REGION_H__

#include "gm_utils.h"

// 区域分配器空间默认大小
#define REGION_SIZE         4096

// 8字节对齐
#define ALIGN_8_SIZE(size)  ((size | 7) & ~7)

// 区域分配器节点
typedef struct region_node
{
    gm_size_t used;         // 已使用的空间
    gm_size_t size;         // 空间有效大小
    gm_void_t *memory;      // 存储地址
    struct region_node *next;
} gm_region_node_t;

// 区域分配器结构
typedef struct region
{
    gm_region_node_t *first;    // 第一个节点
    gm_region_node_t *current;  // 当前节点，通常是最后一个
    gm_size_t region_size;      // 每个节点大小
    gm_size_t total_num;        // 节点数量
    gm_size_t total_size;       // 全局节点的空间
} gm_region_t;



GM_PUBLIC gm_region_t* gm_region_create(gm_size_t size);
GM_PUBLIC gm_void_t* gm_region_alloc(gm_region_t *region, gm_size_t size);
GM_PUBLIC gm_bool_t gm_region_destroy(gm_region_t *region);



gm_int32_t gm_debug_region(void);

#endif /* __GM_REGION_H__ */
