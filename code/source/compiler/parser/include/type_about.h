#ifndef __TYPE_ABOUT_H__
#define __TYPE_ABOUT_H__

#include "ast_builder.h"



GM_PUBLIC gm_size_t get_var_type_size(ast_type_node *type);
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


#endif /* __TYPE_ABOUT_H__ */
