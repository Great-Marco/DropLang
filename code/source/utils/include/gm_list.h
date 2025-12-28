/*************************************************************
 * 文件名称: gm_list.h
 * 文件功能: 定义通用链表的公共接口
 * 
 * 【模块概述】
 * 提供通用链表接口，减少其他模块重复创建链表的工作
 * 
 * 【使用说明】
 * 1. 看注释
 * 
 * 【注意事项】
 * 1. 进行遍历时，需要有头节点，不然会漏掉一个数据
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/



#ifndef __GM_LIST_H__
#define __GM_LIST_H__


#include <DropLang.h>


/******************* 通用内核链表 ******************/
struct gm_list
{
    struct gm_list* prev;               /* 前指针 */
    struct gm_list* next;               /* 后指针 */
};
typedef struct gm_list                  gm_list_t;
typedef struct gm_list*                 gm_list_p;


/**
 * @brief           已知某个结构体中的成员地址求整个结构体的首地址
 * 
 * @param ptr       成员地址
 * @param type      结构体类型
 * @param member    结构体中成员名
 * 
 * @return          对应结构体的首地址
 */
#define gm_list_entry(ptr, type, member) \
    ((type*)((char*)(ptr) - (unsigned long)(&(((type*)(0))->member))))


/**
 * @brief           循环遍历链表，类似于for循环
 * 
 * @param           移动的指针
 * @param           待遍历的链表
 * 
 * @return          空
 */
#define gm_list_for_each(pos, head) \
    for(pos = (head)->next; pos != (head); pos = pos->next)



/**
 * @brief           内联函数，初始化通用链表某个结点
 * 
 * @param p         待初始化的某个结点地址
 * 
 * @return          空 
 */
GM_INLINE void gm_list_init(gm_list_p p)
{
    p->next = p->prev = p;
}



/**
 * @brief           头插法，把p结点插入到以head结点为首的链表头部
 * 
 * @param head      待插入的链表
 * @param p         待插入的结点
 * 
 * @return          空  
 */
GM_INLINE void gm_list_insert_head(gm_list_p head, gm_list_p p)
{
    p->next = head->next;
    p->prev = head;
    head->next->prev = p;
    head->next = p;
}



/**
 * @brief           尾插法，把p结点插入到以head结点为首的链表尾部
 * 
 * @param head      待插入的链表
 * @param p         待插入的结点
 * 
 * @return          空  
 */
GM_INLINE void gm_list_insert_tail(gm_list_p head, gm_list_p p)
{
    p->next = head;
    p->prev = head->prev;
    head->prev->next = p;
    head->prev = p;
}



/**
 * @brief           把p结点从其所在的链表中弹出
 * 
 * @param p         待弹出结点
 * 
 * @return          空 
 */
GM_INLINE void gm_list_remove(gm_list_p p)
{
    p->next->prev = p->prev;
    p->prev->next = p->next;
    p->next = p->prev = p;
}



/**
 * @brief           判断p结点所在链表是否为空
 * 
 * @param p         待判断节点
 * 
 * @return          空 
 */
GM_INLINE gm_bool_t gm_list_isempty(gm_list_p p)
{
    return p->next == p;
}

#endif /* __GM_LIST_H__*/
