/*************************************************************
 * 文件名称: ast_builder.h
 * 文件功能: 定义创建抽象语法树节点的公共接口
 * 
 * 【模块概述】
 * 通过提供抽象语法树的节点创建方法，方便语法分析
 * 
 * 【使用说明】
 * 1. 初始化抽象语法树后，可添加语法节点
 * 
 * 【注意事项】
 * 1. 类型节点的共享池的创建顺序需要在内存池创建后
 * 2. 抽象语法树的销毁应该等到别的编译阶段结束
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#ifndef __AST_BUILDER_H__
#define __AST_BUILDER_H__

#include "symbol_table.h"
#include "lexer.h"

#define AST_TAG         "ast"

// 前向声明
typedef struct astnode astnode;

// ast节点类型枚举
typedef enum
{
    // 容器节点
    ASTNODE_PROGRAM,        // 程序根节点
    ASTNODE_PARAM_LIST,     // 参数列表
    ASTNODE_BLOCK_STMT,     // 复合语句(代码块)

    // 基础节点
    ASTNODE_TYPE,           // 类型节点
    ASTNODE_IDENTIFIER,     // 标识符节点(仅用于声明)

    // 声明节点
    ASTNODE_VARIABLE_DECL,  // 变量声明
    ASTNODE_FUNCTION_DECL,  // 函数声明

    // 语句节点
    ASTNODE_IF_STMT,        // if语句
    ASTNODE_FOR_STMT,       // for循环
    ASTNODE_WHILE_STMT,     // while循环
    ASTNODE_RETURN_STMT,    // return语句

    // 表达式节点
    ASTNODE_UNARY_EXPR,     // 一元表达式
    ASTNODE_BINARY_EXPR,    // 二元表达式
    ASTNODE_LITERAL_EXPR,   // 字面量表达式

    ASTNODE_VAR_REF,        // 变量引用
    ASTNODE_FUNCTION_CALL,  // 函数调用
    ASTNODE_ARRAY_SUBSCRIPT,// 数组下标

} ASTNODE_TYPE_E;

/*************************** 容器节点 *********************/
// 容器类型枚举(用于ContainerNode)
typedef enum
{
    CONTAINER_PROGRAM,      // 程序节点
    CONTAINER_PARAM_LIST,   // 函数参数列表节点
    CONTAINER_BLOCK_STMT,   // 块节点
} CONTAINER_TYPE_E;

// 容器节点定义
typedef struct container_node
{
    ASTNODE_TYPE_E type;    // ast类型
    CONTAINER_TYPE_E c_type;// 种类
    gm_list_t children;     // 子节点链表
    gm_int32_t count;       // 子节点数量
} ast_container_node;

/*************************** 其他节点 *********************/
// 基础类型定义
typedef enum
{
    BASIC_INT = TOKEN_INT,
    BASIC_CHAR,
    BASIC_VOID,
    BASIC_DOUBLE,
} BASIC_TYPE_E;

// 类型节点枚举 (链式结构)
typedef enum 
{
    TYPE_BASIC,         // 基础节点，int这些
    TYPE_POINTER,       // 指针节点
    TYPE_ARRAY,         // 数组节点

    // 可扩展struct等

} KIND_TYPE_E;

// 类型节点定义, 对应 ASTNODE_TYPE
typedef struct type_node
{
    ASTNODE_TYPE_E type;
    KIND_TYPE_E kind;       // 节点种类
    gm_size_t type_size;    // 类型大小
    gm_char_t *type_name;   // 类型名字 int, int*这些

    union type_node_data
    {
        BASIC_TYPE_E basic_type;

        // 指针
        struct
        {
            struct type_node* base_type;
        } pointer;

        // 数组
        struct
        {
            struct type_node* elem_type;
            gm_int32_t size;
        } array;

        // 可扩展struct等

    } data;
} ast_type_node;


// 标识符节点, 对应 ASTNODE_IDENTIFIER
typedef struct identifier_node
{
    ASTNODE_TYPE_E type;
    gm_char_t* name;
} ast_identifier_node;

/*************************** 声明节点 *********************/
// 变量声明节点, 对应 ASTNODE_VARIABLE_DECL
typedef struct var_decl_node
{
    ASTNODE_TYPE_E type;
    ast_type_node* var_type;        // 类型节点
    ast_identifier_node* var_name;  // 变量名
    astnode* init_value;            // 初始化表达式，可选
} ast_var_decl_node;

// 函数声明节点, ASTNODE_FUNCTION_DECL
typedef struct func_decl_node
{
    ASTNODE_TYPE_E type;
    ast_type_node* return_type;     // 返回值
    ast_identifier_node* func_name; // 函数名
    astnode* params;                // 函数参数列表
    astnode* body;                  // 函数体
    scope* func_scope;              // 函数作用域，与符号表相关
} ast_func_decl_node;


/*************************** 语句节点 *********************/
// return语句节点, 对应 ASTNODE_RETURN_STMT
typedef struct return_stmt_node
{
    ASTNODE_TYPE_E type;
    astnode *expr;          // 返回值表达式
} ast_return_stmt_node;

// if语句节点, 对应 ASTNODE_IF_STMT
typedef struct if_stmt_node
{
    ASTNODE_TYPE_E type;
    astnode* condition;     // 条件表达式
    astnode* then_branch;
    astnode* else_branch; 
} ast_if_stmt_node;


/*************************** 表达式节点 *******************/
// 运算符枚举
typedef enum
{
    OP_ADD = TOKEN_ADD,      // +
    OP_SUB,      // -
    OP_MUL,      // *
    OP_DIV,      // /
    OP_ASSIGN,   // =
    OP_EQ,       // ==
    OP_NE,       // !=
    OP_LT,       // <
    OP_GT,       // >
    OP_DEREF,    // * (解引用)
    OP_ADDR,     // & (取地址)
} OPERATOR_TYPE_E;

// 一元表达式节点, 对应 ASTNODE_UNARY_EXPR
typedef struct unary_expr_node
{
    ASTNODE_TYPE_E type;
    OPERATOR_TYPE_E op;         // 操作符
    ast_type_node *expr_type;   // 表达式类型
    astnode* operand;           // 操作数
} ast_unary_expr_node;

// 二元表达式节点, 对应 ASTNODE_BINARY_EXPR
typedef struct binary_expr_node
{
    ASTNODE_TYPE_E type;
    OPERATOR_TYPE_E op;         // 操作符
    ast_type_node *expr_type;   // 表达式类型
    astnode* left;              // 左操作数
    astnode* right;             // 右操作数
} ast_binary_expr_node;


// 变量引用节点, 对应 ASTNODE_VAR_REF
typedef struct var_ref_node
{
    ASTNODE_TYPE_E type;
    ast_identifier_node* var;   // 变量节点
    ast_type_node *expr_type;   // 类型节点
} ast_var_ref_node;

// 函数调用节点, 对应 ASTNODE_FUNCTION_CALL
typedef struct func_call_node
{
    ASTNODE_TYPE_E type;
    ast_type_node *expr_type;   // 类型节点
    astnode* func;              // 函数节点
    ast_container_node* args;   // 函数参数，有点多余
} ast_func_call_node;

// 数组下标节点, 对应 ASTNODE_ARRAY_SUBSCRIPT
typedef struct array_subscript_node
{
    ASTNODE_TYPE_E type;
    astnode* array;   // 代表“数组”的表达式（可以是变量引用，也可以是另一个下标表达式！）
    astnode* index;   // 下标索引表达式（任何求值为整数的表达式）
    ast_type_node *expr_type;
} ast_array_subsrcipt_node;

// 字面量类型
typedef enum
{
    LITERAL_INT,
    LITERAL_CHAR,
    LITERAL_STRING,
    LITERAL_DOUBLE,
} LITERAL_TYPE_E;


// 字面量表达式节点, 对应 ASTNODE_LITERAL_EXPR
typedef struct literal_expr_node
{
    ASTNODE_TYPE_E type;
    LITERAL_TYPE_E literal_type;    // 字面量类型
    ast_type_node *expr_type;       // 类型节点

    gm_char_t *text;        // 记录原文

    union
    {
        gm_char_t   char_val;
        gm_char_t*  string_val;
        gm_int32_t  int_val;
        gm_double_t double_val;
    } value;

} ast_literal_expr_node;


/*************************** AST节点 *********************/
// ast节点定义
typedef struct astnode
{
    gm_list_t list;
    ASTNODE_TYPE_E type;

    union astnode_data
    {
        // 包装专用
        gm_void_t* wrap;

        // 容器节点
        ast_container_node* container;

        // 基础节点
        ast_type_node* type_node;
        ast_identifier_node* indentifier;

        // 声明节点
        ast_var_decl_node* var_decl;
        ast_func_decl_node* func_decl;

        // 语句节点
        ast_return_stmt_node* return_stmt;
        ast_if_stmt_node* if_stmt;

        // 表达式节点
        ast_unary_expr_node* unary_expr;
        ast_binary_expr_node* binary_expr;

        ast_var_ref_node* var_ref;
        ast_func_call_node* func_call;

        ast_literal_expr_node* literal_expr;
        ast_array_subsrcipt_node* array_subscript;
    } data;

} astnode;


// 创建类型节点池，避免重复创建基本类型
typedef struct type_pool
{
    ast_type_node* basic_int;
    ast_type_node* basic_char;
    ast_type_node* basic_void;
    ast_type_node* basic_double;
    ast_type_node* string;      // 常量字符串指针
    ast_type_node* int_p;       // int* 指针
    ast_type_node* char_p;      // char* 指针
    ast_type_node* void_p;      // void* 指针
    ast_type_node* double_p;    // double* 指针
    // 可以添加更多共享的类型节点
} type_pool_t;


// 定义AST树
typedef struct ast
{
    astnode* root;                  // 程序根节点
    gm_region_t *astnode_pool;      // ast节点专用内存池
    gm_string_table_t *string_pool; // 字符串驻留表

    // 类型节点池, 必须在astnode_pool初始化后才能使用
    type_pool_t *type_pool;
} ast_t;

GM_PUBLIC ast_t* ast_create(gm_void_t);
GM_PUBLIC gm_bool_t ast_destroy(ast_t *ast);

GM_PUBLIC gm_size_t get_pointer_size(gm_size_t system_32_or_64);

GM_PUBLIC ast_type_node* create_basic_type_node_from_pool(BASIC_TYPE_E basic_type);
GM_PUBLIC astnode* create_astnode(ast_t *ast, ASTNODE_TYPE_E type);
GM_PUBLIC astnode* create_wrap_astnode(ast_t *ast, ASTNODE_TYPE_E type, gm_void_t *data);
GM_PUBLIC astnode* create_container_node(ast_t *ast, ASTNODE_TYPE_E ast_type,
    CONTAINER_TYPE_E c_type);

GM_PUBLIC gm_bool_t container_add_child(astnode* container, astnode* child);
GM_PUBLIC gm_int32_t container_get_child_count(astnode* container);
GM_PUBLIC astnode* create_program_node(ast_t *ast);
GM_PUBLIC astnode* create_param_list_node(ast_t *ast);
GM_PUBLIC astnode* create_block_stmt_node(ast_t *ast);
GM_PUBLIC ast_type_node* create_basic_type_node(ast_t *ast,
    BASIC_TYPE_E basic_type, gm_char_t *type_name);
GM_PUBLIC ast_type_node* create_pointer_type_node(ast_t *ast,
    ast_type_node* base_type);
GM_PUBLIC ast_type_node* create_array_type_node(ast_t *ast,
    ast_type_node* elem_type, gm_int32_t size);

GM_PUBLIC GM_PUBLIC ast_identifier_node* create_ast_identifier_node(
    ast_t *ast, gm_char_t* name);
GM_PUBLIC ast_var_decl_node* create_ast_var_decl_node(ast_t *ast,
    ast_type_node* var_type, ast_identifier_node* var_name, astnode* init_value);
GM_PUBLIC ast_func_decl_node* create_ast_func_decl_node(ast_t *ast, 
    ast_type_node* return_type, ast_identifier_node* func_name,
    ast_container_node* params, astnode* body, scope* func_scope);
GM_PUBLIC ast_return_stmt_node* create_ast_return_stmt_node(ast_t *ast, astnode *expr);
GM_PUBLIC ast_unary_expr_node* create_ast_unary_expr_node(ast_t *ast, OPERATOR_TYPE_E op,
    astnode* operand);
GM_PUBLIC ast_binary_expr_node* create_ast_binary_expr_node(ast_t *ast, OPERATOR_TYPE_E op,
    astnode* left, astnode* right);
GM_PUBLIC ast_var_ref_node* create_ast_var_ref_node(ast_t *ast, ast_identifier_node* var);
GM_PUBLIC ast_func_call_node* create_ast_func_call_node(ast_t *ast, astnode* func,
    ast_container_node* args);
GM_PUBLIC ast_array_subsrcipt_node* create_ast_array_subsrcipt_node(ast_t *ast, 
    astnode* array, astnode* index);

GM_PUBLIC ast_literal_expr_node* create_literal_char_val(ast_t *ast,
    gm_char_t char_val, gm_char_t *text);
GM_PUBLIC ast_literal_expr_node* create_literal_string_val(ast_t *ast,
    gm_char_t* string_val, gm_char_t *text);
GM_PUBLIC ast_literal_expr_node* create_literal_int_val(ast_t *ast,
    gm_int32_t int_val, gm_char_t *text);
GM_PUBLIC ast_literal_expr_node* create_literal_double_val(ast_t *ast,
    gm_double_t double_val, gm_char_t *text);


#endif /* __AST_BUILDER_H__ */
