/*************************************************************
 * 文件名称: semantic.h
 * 文件功能: 定义语义分析的公共接口
 * 
 * 【模块概述】
 * 通过遍历抽象语法树，检查对应的语义
 * 
 * 【使用说明】
 * 1. semantic_create() 初始化
 * 2. semantic_analysis() 开始语义分析
 * 3. semantic_destroy() 销毁
 * 
 * 【注意事项】
 * 1. 错误提示未完善
 * 2. 部分语义检查未实现，如控制流语句检查
 * 3. 部分语法节点的语义检查未实现，如if语句
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#ifndef __SEMANTIC_H__
#define __SEMANTIC_H__



#include "ast_visitor.h"

#define SMTC_TAG            "semantic"
#define GLOBAL_SCOPE_NAME   "global scope"


// 定义语义分析上下文结构体
typedef struct semantic_context
{
    astnode *root;              // 抽象语法树根节点
    symbol_table_t *table;      // 符号表
    ast_visitor_t *visitor;     // 语义分析的访问者
    ast_type_node *current_return_type; // 专用于函数返回值类型判断
    gm_size_t error_count;      // 错误数量
} semantic_context_t;


GM_PUBLIC semantic_context_t* semantic_create(astnode *root, symbol_table_t *table);
GM_PUBLIC gm_bool_t semantic_analysis(semantic_context_t *context);
GM_PUBLIC gm_bool_t semantic_destroy(semantic_context_t *context);


#endif /* __SEMANTIC_H__ */
