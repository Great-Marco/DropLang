#ifndef __IR_GEN_H__
#define __IR_GEN_H__

#include "DropLang.h"
#include "ast_visitor.h"
#include "gm_hashtable.h"

#define IR_TAG      "ir"

#define IR_HASH_BUCKET_SIZE     32
#define IR_HASH_POOL_SIZE       1024

#define IR_MOUDLE_FUNC_NAME "ir_moudle_func_start"

#define IR_ASSIGN_MSG       "="
#define IR_ADD_MSG          "+"
#define IR_SUB_MSG          "-"
#define IR_MUL_MSG          "*"
#define IR_DIV_MSG          "/"
#define IR_LOAD_MSG         "LOAD"
#define IR_STORE_MSG        "STORE"
#define IR_ALLOCA_MSG       "ALLOCA"
#define IR_JUMP_MSG         "JUMP"
#define IR_LABEL_MSG        "LABEL"
#define IR_RETURN_MSG       "RETURN"

// 中间代码指令类型
typedef enum
{
    IR_NONE,            // 空指令
    IR_LABEL,           // 标签定义
    IR_ASSIGN,          // 赋值操作
    IR_BINARY_OP,       // 二元运算
    IR_UNARY_OP,        // 一元运算
    IR_JUMP,            // 无条件跳转
    IR_COND_JUMP,       // 条件跳转
    IR_FUNCTION_CALL,   // 函数调用
    IR_RETURN,          // 返回指令
    IR_LOAD,            // 加载内存
    IR_STORE,           // 存储到内存
    IR_ALLOCA,          // 栈上分配空间
} IR_INSTRUCTION_TYPE;

// 中间代码操作符
typedef enum
{
    IR_ADD = OP_ADD,
    IR_SUB,
    IR_MUL,
    IR_DIV,
} IR_OPERATOR;


// 变量
typedef struct var_info
{
    gm_char_t *var_name;
    gm_uint32_t first_use;
    gm_uint32_t last_use;
    gm_size_t var_size;
    gm_bool_t is_tmp;
} var_info;


// 函数级别的变量信息表
// typedef struct var_list
// {
//     gm_hashtable_t *var_table;      // 存储var_info
//     gm_list_t list;
//     gm_size_t var_count;
// } var_list;


// 指令
typedef struct ir_instruction
{
    IR_INSTRUCTION_TYPE type;
    gm_char_t *dst;         // 可选
    gm_char_t *src1;        // 
    gm_char_t *src2;        // 可选
    gm_char_t *op_msg;
    // gm_size_t var_size;     // 变量大小专用
    gm_list_t list;
} ir_instruction;


// 基本块
typedef struct ir_baisc_block
{
    gm_char_t *label;
    ir_instruction *instr;
    gm_size_t local_instr_counts;
    gm_list_t list;
} ir_baisc_block;


// 函数集
typedef struct ir_function
{
    gm_char_t *func_name;

    ir_baisc_block *entry_block;
    ir_baisc_block *exit_block;
    gm_size_t local_instr_counts;
    gm_size_t local_block_counts;
    gm_size_t local_var_counts;

    scope *func_scope;
    gm_hashtable_t *var_table;

    gm_list_t list;
} ir_function;

// 整个中间代码指令集信息
typedef struct ir_moudle
{
    ir_function *func;                  // 函数链

    gm_size_t all_func_counts;          // 函数数量统计
    gm_size_t all_block_counts;         // 基本块数量统计
    gm_size_t all_instr_counts;         // 指令数量统计
    gm_size_t gloabl_var_counts;        // 全局变量统计

} ir_moudle;


// 中间代码上下文
typedef struct ir_context
{
    astnode *root;                  // 抽象语法树
    ast_visitor_t *visitor;         // 访问者
    gm_region_t *ir_pool;           // 内存池
    gm_char_t *output_file_name;    // 输出的文件名

    ir_moudle *moudle;

    gm_char_t *current_result;      // 当前结果
    ir_baisc_block *current_block;  // 当前基本块
    ir_function *current_function;  // 当前函数

    gm_size_t temp_var_counts;      // 临时变量起名器
    gm_size_t temp_label_counts;    // 临时标签起名器

    gm_uint32_t current_instr_index;// 当前指令索引
    gm_hashtable_t *var_table;

} ir_context_t;


GM_PUBLIC ir_context_t* ir_init(astnode *root, gm_char_t *name);
GM_PUBLIC gm_bool_t ir_generate(ir_context_t *context);
GM_PUBLIC gm_bool_t ir_destroy(ir_context_t *context);


#endif /* __IR_GEN_H__ */
