

#include "ir_gen.h"

#if 0
GM_LOCAL IR_Instruction* ir_instruction_create(gm_char_t *dst, gm_char_t *src1, gm_char_t *src2)
{
    // GM_PARAM_CHECK(GM_NULL == dst, GM_NULL);
    // GM_PARAM_CHECK(GM_NULL == src1, GM_NULL);
    // GM_PARAM_CHECK(GM_NULL == src2, GM_NULL);

    IR_Instruction *i = GM_NULL;
    i = (IR_Instruction*)GM_MALLOC(sizeof(IR_Instruction));
    if(GM_NULL == i)
    {
        GM_DEBUG(IR_TAG, "i GM_MALLOC fail\n");
        return GM_NULL;
    }

    // GM_MEMSET((gm_void_t*)i, 0, sizeof(IR_Instruction));
    i->op = IR_NONE;
    i->dst = dst;
    i->src1 = src1;
    i->src2 = src2;

    i->op_msg = GM_NULL;
    i->next = GM_NULL;

    return i;
}


GM_LOCAL gm_bool_t ir_add_op_gen(IR_Instruction *i)
{
    GM_PARAM_CHECK(GM_NULL == i, GM_FALSE);

    gm_size_t dst_len = GM_STRLEN(i->dst);
    gm_size_t src1_len = GM_STRLEN(i->src1);
    gm_size_t src2_len = GM_STRLEN(i->src2);

    gm_size_t msg_len = dst_len + src1_len + src2_len + 6;
    i->op_msg = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * (msg_len+1));
    if(GM_NULL == i->op_msg)
    {
        GM_DEBUG(IR_TAG, "i->op_msg GM_MALLOC fail\n");
        return GM_FALSE;
    }

    snprintf(i->op_msg, msg_len+1, "%s = %s + %s", i->dst, i->src1, i->src2);
     i->op_msg[msg_len] = '\0';

    i->op = IR_ADD;

    return GM_TRUE;
}


GM_LOCAL gm_bool_t ir_sub_op_gen(IR_Instruction *i)
{
    GM_PARAM_CHECK(GM_NULL == i, GM_FALSE);

    gm_size_t dst_len = GM_STRLEN(i->dst);
    gm_size_t src1_len = GM_STRLEN(i->src1);
    gm_size_t src2_len = GM_STRLEN(i->src2);

    gm_size_t msg_len = dst_len + src1_len + src2_len + 6;
    i->op_msg = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * (msg_len+1));
    if(GM_NULL == i->op_msg)
    {
        GM_DEBUG(IR_TAG, "i->op_msg GM_MALLOC fail\n");
        return GM_FALSE;
    }

    snprintf(i->op_msg, msg_len+1, "%s = %s - %s", i->dst, i->src1, i->src2);
    i->op_msg[msg_len] = '\0';

    i->op = IR_SUB;

    return GM_TRUE;
}


GM_LOCAL gm_bool_t ir_load_op_gen(IR_Instruction *i)
{
    GM_PARAM_CHECK(GM_NULL == i, GM_FALSE);

    gm_size_t dst_len = GM_STRLEN(i->dst);
    gm_size_t src1_len = GM_STRLEN(i->src1);

    gm_size_t msg_len = dst_len + src1_len + 10;
    i->op_msg = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * (msg_len+1));
    if(GM_NULL == i->op_msg)
    {
        GM_DEBUG(IR_TAG, "i->op_msg GM_MALLOC fail\n");
        return GM_FALSE;
    }

    snprintf(i->op_msg, msg_len+1, "LOAD %s, [%s]", i->dst, i->src1);
    i->op_msg[msg_len] = '\0';

    i->op = IR_LOAD;

    return GM_TRUE;
}


GM_LOCAL gm_bool_t ir_store_op_gen(IR_Instruction *i)
{
    GM_PARAM_CHECK(GM_NULL == i, GM_FALSE);

    gm_size_t dst_len = GM_STRLEN(i->dst);
    gm_size_t src1_len = GM_STRLEN(i->src1);

    gm_size_t msg_len = dst_len + src1_len + 11;
    i->op_msg = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * (msg_len+1));
    if(GM_NULL == i->op_msg)
    {
        GM_DEBUG(IR_TAG, "i->op_msg GM_MALLOC fail\n");
        return GM_FALSE;
    }

    snprintf(i->op_msg, msg_len+1, "STORE [%s], %s", i->dst, i->src1);
    i->op_msg[msg_len] = '\0';

    i->op = IR_LOAD;

    return GM_TRUE;
}


GM_LOCAL gm_bool_t ir_jump_op_gen(IR_Instruction *i)
{
    GM_PARAM_CHECK(GM_NULL == i, GM_FALSE);

    gm_size_t dst_len = GM_STRLEN(i->dst);

    gm_size_t msg_len = dst_len + 5;
    i->op_msg = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * (msg_len+1));
    if(GM_NULL == i->op_msg)
    {
        GM_DEBUG(IR_TAG, "i->op_msg GM_MALLOC fail\n");
        return GM_FALSE;
    }

    snprintf(i->op_msg, msg_len+1, "JUMP %s", i->dst);
    i->op_msg[msg_len] = '\0';

    i->op = IR_LOAD;

    return GM_TRUE;
}




GM_LOCAL gm_bool_t ir_all_init(gm_void_t)
{
    IR_Instruction *i = GM_NULL;
    i = ir_instruction_create("c", "a", "b1");
    ir_add_op_gen(i);
    GM_DEBUG(IR_TAG, "%s\n", i->op_msg);

    i = ir_instruction_create("result_z", "result_x", "1");
    ir_sub_op_gen(i);
    GM_DEBUG(IR_TAG, "%s\n", i->op_msg);

    i = ir_instruction_create("result", "x+i", GM_NULL);
    ir_load_op_gen(i);
    GM_DEBUG(IR_TAG, "%s\n", i->op_msg);

    i = ir_instruction_create("x+i", "result", GM_NULL);
    ir_store_op_gen(i);
    GM_DEBUG(IR_TAG, "%s\n", i->op_msg);

    i = ir_instruction_create("func", GM_NULL, GM_NULL);
    ir_jump_op_gen(i);
    GM_DEBUG(IR_TAG, "%s\n", i->op_msg);

    return GM_TRUE;
}



int ir_test(void)
{
    GM_DEBUG(IR_TAG, "start\n");

    ir_all_init();

    GM_DEBUG(IR_TAG, "finish\n");
    return 1;
}
#endif

ir_context_t* g_ir_context = GM_NULL;

gm_bool_t ir_visit_container(ast_container_node* node, gm_void_t *context);
gm_bool_t ir_visit_type(ast_type_node* node, gm_void_t *context);
gm_bool_t ir_visit_indentifier(ast_identifier_node* node, gm_void_t *context);
gm_bool_t ir_visit_var_decl(ast_var_decl_node* node, gm_void_t *context);
gm_bool_t ir_visit_func_decl(ast_func_decl_node* node, gm_void_t *context);
gm_bool_t ir_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context);
gm_bool_t ir_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context);
gm_bool_t ir_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context);
gm_bool_t ir_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context);
gm_bool_t ir_visit_var_ref(ast_var_ref_node* node, gm_void_t *context);
gm_bool_t ir_visit_func_call(ast_func_call_node* node, gm_void_t *context);
gm_bool_t ir_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context);


// 定义中间代码生成的访问者
ast_visitor_t g_ir_visitor =
{
    .visit_container = ir_visit_container,
    .visit_type = ir_visit_type,
    .visit_indentifier = ir_visit_indentifier,
    .visit_var_decl = ir_visit_var_decl,
    .visit_func_decl = ir_visit_func_decl,
    .visit_return_stmt = ir_visit_return_stmt,
    .visit_if_stmt = ir_visit_if_stmt,
    .visit_unary_expr = ir_visit_unary_expr,
    .visit_binary_expr = ir_visit_binary_expr,
    .visit_var_ref = ir_visit_var_ref,
    .visit_func_call = ir_visit_func_call,
    .visit_literal_expr = ir_visit_literal_expr,
};


gm_bool_t ir_visit_container(ast_container_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_type(ast_type_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_indentifier(ast_identifier_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_var_decl(ast_var_decl_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_func_decl(ast_func_decl_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}
gm_bool_t ir_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}
gm_bool_t ir_visit_var_ref(ast_var_ref_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_func_call(ast_func_call_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

gm_bool_t ir_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context)
{
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

GM_PUBLIC gm_bool_t ir_code_output(ir_context_t *context)
{
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);


    return GM_TRUE;
}


GM_PUBLIC ir_context_t* ir_code_init(astnode *root)
{
    GM_PARAM_CHECK(GM_NULL == root, GM_NULL);

    ir_context_t *ctx = GM_NULL;

    ctx = (ir_context_t*)GM_MALLOC(sizeof(ir_context_t));
    if(GM_NULL == ctx)
    {
        GM_DEBUG(IR_TAG, "ctx GM_MALLOC fail\n");
        return GM_NULL;
    }

    return ctx;
}

GM_PUBLIC gm_bool_t ir_code_gen(ir_context_t *context)
{
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_bool_t status = GM_FALSE;
    g_ir_context = context;


    return status;
}

GM_PUBLIC gm_bool_t ir_code_destroy(ir_context_t *context)
{
    GM_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    GM_FREE(context);
    g_ir_context = GM_NULL;

    return GM_FALSE;
}