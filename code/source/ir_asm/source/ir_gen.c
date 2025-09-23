

#include "ir_gen.h"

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