/**********************************************************
 * 文件名称: type_about.c
 * 文件功能: 与类型操作相关的具体实现
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 略
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#include "parser.h"

// 打印类型
GM_PUBLIC gm_bool_t print_type_node(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return GM_TRUE;
}

// 检查类型是否相同
GM_PUBLIC gm_bool_t is_strictly_same_type(ast_type_node* type1, ast_type_node* type2)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type1, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type2, GM_FALSE);

    // 直接比较类型名字的字符串
    if(type1->type_name && type2->type_name)
    {
        return !GM_STRCMP(type1->type_name, type2->type_name);
    }

    return GM_FALSE;
}

// 检查是否为空类型
GM_PUBLIC gm_bool_t is_void_type(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return ((type->kind == TYPE_BASIC) &&
        (type->data.basic_type == BASIC_VOID));
}

// 检查是否为整数类型
GM_PUBLIC gm_bool_t is_int_type(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return ((type->kind == TYPE_BASIC) &&
        (type->data.basic_type == BASIC_INT));
}

// 检查是否为浮点
GM_PUBLIC gm_bool_t is_double_type(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return ((type->kind == TYPE_BASIC) &&
        (type->data.basic_type == BASIC_DOUBLE));
}

// 检查是否为基础类型
GM_PUBLIC gm_bool_t is_basic_type(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return type->kind == TYPE_BASIC;
}

// 检查是否为指针类型
GM_PUBLIC gm_bool_t is_pointer_type(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return type->kind == TYPE_POINTER;
}

// 检查是否为数组类型
GM_PUBLIC gm_bool_t is_array_type(ast_type_node* type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, GM_FALSE);

    return type->kind == TYPE_ARRAY;
}

// 基本类型之间的隐式转换规则
GM_PUBLIC gm_bool_t can_convert_basic_types(ast_type_node* from, ast_type_node* to)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == from, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == to, GM_FALSE);

    BASIC_TYPE_E from_type = from->data.basic_type;
    BASIC_TYPE_E to_type = to->data.basic_type;

    // 定义隐式转换规则（类似C语言的规则）
    static gm_bool_t conversion_table[4][4] = {
        // to: int char void double
        /* from: int */     {1, 1, 0, 1},
        /* from: char */    {1, 1, 0, 1},
        /* from: void */    {0, 0, 0, 0},
        /* from: double */  {1, 1, 0, 1}
    };

    // 检查转换表
    if (from_type < BASIC_DOUBLE && to_type < BASIC_DOUBLE)
    {
        return conversion_table[from_type - BASIC_INT][to_type - BASIC_INT];
    }
    
    return GM_FALSE;
}

// 指针类型之间的转换检查
GM_PUBLIC gm_bool_t can_convert_pointers(
    ast_type_node* from_ptr, ast_type_node* to_ptr)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == from_ptr, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == to_ptr, GM_FALSE);

    ast_type_node* from_base = from_ptr->data.pointer.base_type;
    ast_type_node* to_base = to_ptr->data.pointer.base_type;

    // 1、相同基类型的指针可以转换
    if (is_strictly_same_type(from_base, to_base))
    {
        return GM_TRUE;
    }

    // 2、void指针可以与其他任何指针相互转换
    if (is_void_type(from_base) || is_void_type(to_base))
    {
        return GM_TRUE;
    }

    // 3、空指针常量可以转换为任何指针类型
    // if (is_null_pointer_type(from_ptr))
    // {
    //     return GM_TRUE;
    // }
    
    // 4、const限定符的转换（从非const到const是安全的）
    // if (is_const_qualified(to_base) && !is_const_qualified(from_base))
    // {
    //     // 检查基类型是否相同（忽略const限定符）
    //     ast_type_node* non_const_to = remove_const_qualifier(to_base);
    //     ast_type_node* non_const_from = remove_const_qualifier(from_base);

    //     return is_strictly_same_type(non_const_from, non_const_to);
    // }

    // 5、结构体/联合体指针的兼容性（需要检查结构兼容性）
    // if (is_struct_type(from_base) && is_struct_type(to_base)) 
    // {
    //     return are_struct_types_compatible(from_base, to_base);
    // }

    return GM_FALSE;
}

// 检查是否可以进行隐式转换
GM_PUBLIC gm_bool_t can_convert_implicitly(ast_type_node* from, ast_type_node* to)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == from, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == to, GM_FALSE);;

    // 1、相同类型总是可以转换
    if(is_strictly_same_type(from, to))
    {
        return GM_TRUE;
    }

    // 2、基本类型之间的隐式转换
    if (is_basic_type(from) && is_basic_type(to))
    {
        return can_convert_basic_types(from, to);
    }

    // 3、指针类型之间的转换
    if (is_pointer_type(from) && is_pointer_type(to))
    {
        return can_convert_pointers(from, to);
    }

    // 4、数组到指针的转换（数组衰减）
    // if (is_array_type(from) && is_pointer_type(to))
    // {
    //     return is_array_to_pointer_compatible(from, to);
    // }

    // 5、 空指针常量（0或NULL）到任何指针类型的转换
    // if (is_null_pointer_constant(from) && is_pointer_type(to))
    // {
    //     return GM_TRUE;
    // }

    // 6、函数到函数指针的转换
    // if (is_function_type(from) && is_pointer_to_function_type(to))
    // {
    //     return is_function_to_pointer_compatible(from, to);
    // }

    return GM_FALSE;
}

// 类型兼容性检查
GM_PUBLIC gm_bool_t is_type_compatible(ast_type_node* expected,
    ast_type_node* actual, gm_bool_t allow_implicit_conversion)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == expected, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == actual, GM_FALSE);

    // 1、如果两个类型相同，直接返回
    if(is_strictly_same_type(expected, actual))
    {
        return GM_TRUE;
    }

    // 2、如果允许隐式转换，则尝试转换
    if(allow_implicit_conversion)
    {
        return can_convert_implicitly(actual, expected);
    }

    return GM_FALSE;
}

// 常数类型提升规则（类似C语言的规则）
GM_PUBLIC ast_type_node* promote_arithmetic_types(ast_type_node* left, ast_type_node* right)
{
    // 如果两个类型相同，直接返回
    if (is_strictly_same_type(left, right))
    {
        return left;
    }

    // 类型提升规则：double > int > char
    if (is_double_type(left) || is_double_type(right))
    {
        return create_basic_type_node_from_pool(BASIC_DOUBLE);
    }

    if (is_int_type(left) || is_int_type(right))
    {
        return create_basic_type_node_from_pool(BASIC_INT);
    }

    // 默认返回int类型
    return create_basic_type_node_from_pool(BASIC_INT);
}

// 获取表达式类型
GM_PUBLIC ast_type_node* get_ast_expr_type(astnode *node)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == node, GM_NULL);

    switch (node->type)
    {
        case ASTNODE_UNARY_EXPR:
            return node->data.unary_expr->expr_type;

        case ASTNODE_BINARY_EXPR:
           return node->data.binary_expr->expr_type;

        case ASTNODE_LITERAL_EXPR:
            return node->data.literal_expr->expr_type;

        case ASTNODE_VAR_REF:
            return node->data.var_ref->expr_type;

        case ASTNODE_FUNCTION_CALL:
            return node->data.func_call->expr_type;

        case ASTNODE_ARRAY_SUBSCRIPT:
            return node->data.array_subscript->expr_type;

        default:
            return GM_NULL;
    }
}

// 推导一元表达式类型
GM_PUBLIC ast_type_node* infer_unary_expr_node(ast_unary_expr_node* expr)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == expr, GM_NULL);
    ast_type_node *n = GM_NULL;
    switch(expr->op)
    {
        case OP_DEREF:

            break;
        case OP_ADDR:

            break;
    }

    return n;
}

// 推导二元表达式类型
GM_PUBLIC ast_type_node* infer_binary_expr_node(ast_binary_expr_node* expr)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == expr, GM_NULL);

    ast_type_node *left_type = get_ast_expr_type(expr->left);
    ast_type_node *right_type = get_ast_expr_type(expr->right);

    // 如果存在非常量表达式，则类型推导延迟到语义分析阶段
    if(GM_NULL == left_type || GM_NULL == right_type)
    {
        return GM_NULL;
    }

    ast_type_node *n = GM_NULL;
    switch (expr->op)
    {
        case OP_ADD:
        case OP_SUB:
        case OP_MUL:
        case OP_DIV:
            n = promote_arithmetic_types(left_type, right_type);
            break;

        case OP_EQ:
        case OP_NE:
        case OP_LT:
        case OP_GT:
            n = create_basic_type_node_from_pool(BASIC_INT);
            break;

        case OP_ASSIGN:
            n = left_type;
            break;
        
        default:
            break;
    }
    return n;
}

// 获取变量类型的大小，未完善
GM_PUBLIC gm_size_t get_var_type_size(ast_type_node *type)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == type, 0);

    gm_size_t size = 0;
    switch (type->kind)
    {
        case TYPE_BASIC:

            switch (type->data.basic_type)
            {
                case BASIC_CHAR:
                    size = 1;
                    break;
                case BASIC_INT:
                    size = 4;
                    break;
                case BASIC_DOUBLE:
                    size = 8;
                    break;
                default:
                    break;
            }
            break;

        case TYPE_POINTER:
            size = get_pointer_size(32); // 需要根据命令行确定系统架构
            break;

        case TYPE_ARRAY:
            // 递归计算数组元素的大小
            size = get_var_type_size(type->data.array.elem_type);
            size *= type->data.array.size;
            break;

        default:
            break;
    }

    type->type_size = size;
    return size;
}

