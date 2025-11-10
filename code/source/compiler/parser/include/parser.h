#ifndef __PARSER_H__
#define __PARSER_H__


#include "DropLang.h"
#include "gm_region.h"
#include "gm_string.h"
#include "gm_list.h"
#include "lexer.h"

#define PARSER_TAG       "parser"

typedef struct astnode astnode;

typedef enum
{
    STMT_VAR_DECL,      // 变量声明
    STMT_TYPE_DEF,      // 类类型定义 (struct/union/enum)
    STMT_FUNC_DECL_DEF,
    STMT_FUNC_DECL,     // 函数声明
    STMT_FUNC_DEF,      // 函数定义
    STMT_TYPEDEF,       // typedef语句
    STMT_EOF,           // 文件结束语句

    STMT_UNKNOWN        // 未知类型（错误处理）
} GlobalStmtType;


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
    CONTAINER_PROGRAM,
    CONTAINER_PARAM_LIST,
    CONTAINER_BLOCK_STMT,
} CONTAINER_TYPE_E;

typedef struct container_node
{
    ASTNODE_TYPE_E type;
    CONTAINER_TYPE_E c_type;
    gm_list_t children;
    gm_int32_t count;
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
    TYPE_BASIC,
    TYPE_POINTER,
    TYPE_ARRAY,
} KIND_TYPE_E;

// 类型节点定义, 对应 ASTNODE_TYPE
typedef struct type_node
{
    ASTNODE_TYPE_E type;
    KIND_TYPE_E kind;

    gm_char_t *type_name;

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
    ast_type_node* var_type;
    ast_identifier_node* var_name;
    astnode* init_value;    // 可选
} ast_var_decl_node;

// 函数声明节点, ASTNODE_FUNCTION_DECL
typedef struct func_decl_node
{
    ASTNODE_TYPE_E type;
    ast_type_node* return_type;
    ast_identifier_node* func_name;
    astnode* params;
    astnode* body;
} ast_func_decl_node;


/*************************** 语句节点 *********************/
// return语句节点, 对应 ASTNODE_RETURN_STMT
typedef struct return_stmt_node
{
    ASTNODE_TYPE_E type;
    astnode *expr;
} ast_return_stmt_node;

// if语句节点, 对应 ASTNODE_IF_STMT
typedef struct if_stmt_node
{
    ASTNODE_TYPE_E type;
    astnode* condition;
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
    OPERATOR_TYPE_E op;
    ast_type_node *expr_type;
    astnode* operand;
} ast_unary_expr_node;

// 二元表达式节点, 对应 ASTNODE_BINARY_EXPR
typedef struct binary_expr_node
{
    ASTNODE_TYPE_E type;
    OPERATOR_TYPE_E op;
    ast_type_node *expr_type;
    astnode* left;
    astnode* right;
} ast_binary_expr_node;


// 变量引用节点, 对应 ASTNODE_VAR_REF
typedef struct var_ref_node
{
    ASTNODE_TYPE_E type;
    ast_identifier_node* var;
    ast_type_node *expr_type;
} ast_var_ref_node;

// 函数调用节点, 对应 ASTNODE_FUNCTION_CALL
typedef struct func_call_node
{
    ASTNODE_TYPE_E type;
    ast_type_node *expr_type;
    astnode* func;
    ast_container_node* args;
} ast_func_call_node;

// 数组下标节点, 对应 ASTNODE_ARRAY_SUBSCRIPT
typedef struct array_subscript_node
{
    ASTNODE_TYPE_E type;
    astnode* array;   // 代表“数组”的表达式（可以是变量引用，也可以是另一个下标表达式！）
    astnode* index;   // 下标索引表达式（任何求值为整数的表达式）
    ast_type_node *expr_type;
} ast_array_subsrcipt_node;

typedef enum {
    // 字面量类型
    LITERAL_INT,
    LITERAL_CHAR,
    LITERAL_STRING,
    LITERAL_DOUBLE,
} LITERAL_TYPE_E;


// 字面量表达式节点, 对应 ASTNODE_LITERAL_EXPR
typedef struct literal_expr_node
{
    ASTNODE_TYPE_E type;
    LITERAL_TYPE_E literal_type;
    ast_type_node *expr_type;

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

typedef struct parser
{
    type_pool_t *type_pool;
    gm_region_t *node_pool;
    gm_string_table_t *string_pool;
    gm_size_t size;
    astnode* program;
    gm_size_t stmt_num;
} Parser;



GM_PUBLIC Parser* parser_init(gm_void_t);
GM_PUBLIC gm_bool_t parser_analysis(gm_void_t);
GM_PUBLIC gm_bool_t parser_destroy(Parser *parser);
GM_PUBLIC gm_void_t* parser_alloc(gm_size_t size);
GM_PUBLIC gm_uint8_t* parser_string_alloc(gm_char_t *string, gm_int32_t length);


/*********************** AST 创建相关 ******************/
GM_PUBLIC gm_bool_t ast_builder(gm_void_t);

GM_PUBLIC type_pool_t* create_type_pool(gm_void_t);
GM_PUBLIC ast_type_node* create_basic_type_node_from_pool(BASIC_TYPE_E basic_type);
GM_PUBLIC astnode* create_astnode(ASTNODE_TYPE_E type);
GM_PUBLIC astnode* create_wrap_astnode(ASTNODE_TYPE_E type, gm_void_t *data);
GM_PUBLIC astnode* create_container_node(ASTNODE_TYPE_E ast_type,
    CONTAINER_TYPE_E c_type);

GM_PUBLIC gm_bool_t container_add_child(astnode* container, astnode* child);
GM_PUBLIC gm_int32_t container_get_child_count(astnode* container);
GM_PUBLIC astnode* create_program_node(gm_void_t);
GM_PUBLIC astnode* create_param_list_node(gm_void_t);
GM_PUBLIC astnode* create_block_stmt_node(gm_void_t);
GM_PUBLIC ast_type_node* create_basic_type_node(BASIC_TYPE_E basic_type,
    gm_char_t *type_name);
GM_PUBLIC ast_type_node* create_pointer_type_node(ast_type_node* base_type);
GM_PUBLIC ast_type_node* create_array_type_node(ast_type_node* elem_type,
    gm_int32_t size);

GM_PUBLIC GM_PUBLIC ast_identifier_node* create_ast_identifier_node(gm_char_t* name);
GM_PUBLIC ast_var_decl_node* create_ast_var_decl_node(ast_type_node* var_type,
    ast_identifier_node* var_name, astnode* init_value);
GM_PUBLIC ast_func_decl_node* create_ast_func_decl_node(
    ast_type_node* return_type, ast_identifier_node* func_name,
    ast_container_node* params, astnode* body);
GM_PUBLIC ast_return_stmt_node* create_ast_return_stmt_node(astnode *expr);
GM_PUBLIC ast_unary_expr_node* create_ast_unary_expr_node(OPERATOR_TYPE_E op,
    astnode* operand);
GM_PUBLIC ast_binary_expr_node* create_ast_binary_expr_node(OPERATOR_TYPE_E op,
    astnode* left, astnode* right);
GM_PUBLIC ast_var_ref_node* create_ast_var_ref_node(ast_identifier_node* var);
GM_PUBLIC ast_func_call_node* create_ast_func_call_node(astnode* func,
    ast_container_node* args);
GM_PUBLIC ast_array_subsrcipt_node* create_ast_array_subsrcipt_node(
    astnode* array, astnode* index);

GM_PUBLIC ast_literal_expr_node* create_literal_char_val(
    gm_char_t char_val, gm_char_t *text);
GM_PUBLIC ast_literal_expr_node* create_literal_string_val(
    gm_char_t* string_val, gm_char_t *text);
GM_PUBLIC ast_literal_expr_node* create_literal_int_val(
    gm_int32_t int_val, gm_char_t *text);
GM_PUBLIC ast_literal_expr_node* create_literal_double_val(
    gm_double_t double_val, gm_char_t *text);


/******************* 访问遍历 AST 相关 *********************/
// 访问者
typedef struct ast_visitor
{
    // 容器节点
    gm_bool_t (*visit_container) (ast_container_node* node, gm_void_t *context);

    // 基础节点
    gm_bool_t (*visit_type) (ast_type_node* node, gm_void_t *context);
    gm_bool_t (*visit_indentifier) (ast_identifier_node* node, gm_void_t *context);

    // 声明节点
    gm_bool_t (*visit_var_decl) (ast_var_decl_node* node, gm_void_t *context);
    gm_bool_t (*visit_func_decl) (ast_func_decl_node* node, gm_void_t *context);

    // 语句节点
    gm_bool_t (*visit_return_stmt) (ast_return_stmt_node* node, gm_void_t *context);
    gm_bool_t (*visit_if_stmt) (ast_if_stmt_node* node, gm_void_t *context);

    // 表达式节点
    gm_bool_t (*visit_unary_expr) (ast_unary_expr_node* node, gm_void_t *context);
    gm_bool_t (*visit_binary_expr) (ast_binary_expr_node* node, gm_void_t *context);
    gm_bool_t (*visit_var_ref) (ast_var_ref_node* node, gm_void_t *context);
    gm_bool_t (*visit_func_call) (ast_func_call_node* node, gm_void_t *context);
    gm_bool_t (*visit_literal_expr) (ast_literal_expr_node* node, gm_void_t *context);

} ast_visitor_t;

GM_PUBLIC gm_bool_t astnode_visit(astnode* node,
    ast_visitor_t* visitor, gm_void_t* context);


/*************************** 类型相关 ************************/
GM_PUBLIC ast_type_node* get_ast_expr_type(astnode *node);
GM_PUBLIC gm_bool_t is_type_compatible(ast_type_node* expected,
    ast_type_node* actual, gm_bool_t allow_implicit_conversion);
GM_PUBLIC gm_bool_t is_strictly_same_type(ast_type_node* type1,
    ast_type_node* type2);

GM_PUBLIC gm_bool_t is_void_type(ast_type_node* type);
GM_PUBLIC gm_bool_t is_int_type(ast_type_node* type);
GM_PUBLIC gm_bool_t is_double_type(ast_type_node* type);
GM_PUBLIC gm_bool_t is_basic_type(ast_type_node* type);
GM_PUBLIC gm_bool_t is_pointer_type(ast_type_node* type);
GM_PUBLIC gm_bool_t is_array_type(ast_type_node* type);

GM_PUBLIC gm_bool_t can_convert_basic_types(ast_type_node* from, ast_type_node* to);
GM_PUBLIC gm_bool_t can_convert_pointers(
    ast_type_node* from_ptr, ast_type_node* to_ptr);
GM_PUBLIC gm_bool_t can_convert_implicitly(ast_type_node* from, ast_type_node* to);

GM_PUBLIC ast_type_node* promote_arithmetic_types(
    ast_type_node* left, ast_type_node* right);

GM_PUBLIC ast_type_node* infer_unary_expr_node(ast_unary_expr_node* expr);
GM_PUBLIC ast_type_node* infer_binary_expr_node(ast_binary_expr_node* expr);


#endif /* __PARSER_H__ */