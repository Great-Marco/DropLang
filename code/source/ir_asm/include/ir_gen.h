#ifndef __IR_GEN_H__
#define __IR_GEN_H__

#include "DropLang.h"
#include "parser.h"

#define IR_TAG      "ir"

#define ADD_OP      "ADD"
#define SUB_OP      "SUB"
#define MUL_OP      "MUL"
#define DIV_OP      "DIV"
#define LOAD_OP     "LOAD"
#define STORE_OP    "STORE"
#define JUMP        "JUMP"


typedef enum
{
    IR_NONE,
    IR_ADD,
    IR_SUB,
    IR_MUL,
    IR_DIV,
    IR_LOAD,
    IR_STORE,
    IR_JUMP
} IR_OP_TYPE;


typedef struct ir_instruction
{
    IR_OP_TYPE op;
    gm_char_t *dst;
    gm_char_t *src1;
    gm_char_t *src2;

    gm_char_t *op_msg;

    struct ir_instruction *next;
} IR_Instruction;


typedef struct ir_function
{
    gm_char_t *func_name;
    IR_Instruction *insts;
    gm_size_t insts_count;

} IR_Function;

typedef struct ir_context
{
    gm_size_t instruction_counts;   // 指令数量统计
    astnode *root;
    ast_visitor_t *visitor;
} ir_context_t;



GM_PUBLIC ir_context_t* ir_code_init(astnode *root);
GM_PUBLIC gm_bool_t ir_code_gen(ir_context_t *context);
GM_PUBLIC gm_bool_t ir_code_destroy(ir_context_t *context);
GM_PUBLIC gm_bool_t ir_code_output(ir_context_t *context);

#endif /* __IR_GEN_H__ */