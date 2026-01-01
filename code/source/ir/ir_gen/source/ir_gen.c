/**********************************************************
 * 文件名称: ir_gen.c
 * 文件功能: 中间代码生成的具体实现
 * 
 * 【实现概述】
 * 1. 通过访问者模式遍历抽象语法树，对每个函数生成中间代码，同时记录
 * 变量的活跃区间信息，为虚拟寄存器分配做好准备
 * 2. 每个作用域对应一个基本块
 * 
 * 【核心算法】
 * 1. 访问者模式遍历抽象语法树
 * 
 * 【性能考虑】
 * 1. 指令、函数、临时变量等空间申请采用内存池
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/



#include "ir_gen.h"
#include "gm_file.h"

// 打印函数指针
typedef gm_bool_t (*ir_output_print)(gm_file_buffer_t *fb,
    GM_CONST gm_char_t *format, ...);

GM_LOCAL gm_bool_t ir_visit_container(ast_container_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_type(ast_type_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_indentifier(ast_identifier_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_var_decl(ast_var_decl_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_func_decl(ast_func_decl_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_var_ref(ast_var_ref_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_func_call(ast_func_call_node* node, gm_void_t *context);
GM_LOCAL gm_bool_t ir_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context);


// 定义中间代码生成的访问者
GM_LOCAL ast_visitor_t g_ir_visitor =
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


// 从区域分配器中申请内存
GM_LOCAL gm_void_t* ir_alloc(ir_context_t *context, gm_size_t size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);

    return gm_region_alloc(context->ir_pool, size);
}

// 获取数字的位数
GM_LOCAL gm_size_t get_number_size(gm_size_t num)
{
    gm_size_t i = 1;
    for(; num >= 10; i++)
    {
        num /= 10;
    }

    return i;
}

// 创建新的临时变量
GM_LOCAL gm_char_t* create_new_temp_var(ir_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);

    gm_size_t size = get_number_size(context->temp_var_counts);
    gm_char_t * var = (gm_char_t*)ir_alloc(context, sizeof(gm_char_t) *(size + 2));
    if(!var)
    {
        GM_DEBUG(IR_TAG, "var ir_alloc fail\n");
        return GM_NULL;
    }

    // 用数字编号区分变量名字
    GM_SPRINTF(var, "t%d", context->temp_var_counts);
    var[size+1] = '\0';
    context->temp_var_counts++;

    return var;
}

// 创建新的标签
GM_LOCAL gm_char_t* create_new_label(ir_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);

    gm_size_t size = get_number_size(context->temp_var_counts);
    gm_char_t * label = (gm_char_t*)ir_alloc(context, sizeof(gm_char_t) *(size + 2));
    if(!label)
    {
        GM_DEBUG(IR_TAG, "label ir_alloc fail\n");
        return GM_NULL;
    }

    // 用数字编号区分标签名字
    GM_SPRINTF(label, "L%d", context->temp_label_counts);
    label[size+1] = '\0';
    context->temp_label_counts++;

    return label;
}

// 创建变量信息节点
GM_LOCAL var_info* create_var_info(ir_context_t *context,
    gm_char_t *var_name, gm_size_t var_size, gm_uint32_t first_use)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == var_name, GM_NULL);

    var_info *var = (var_info*)ir_alloc(context, sizeof(var_info));
    if(!var)
    {
        GM_DEBUG(IR_TAG, "var ir_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)var, 0, sizeof(var_info));

    var->var_name = var_name;
    var->var_size = var_size;
    var->first_use = first_use;
    var->last_use = first_use;

    return var;
}

// 把变量添加到变量表中
GM_LOCAL gm_bool_t add_var_info(ir_context_t *context, var_info *info)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == info, GM_FALSE);

    gm_hashtable_t *ht = GM_NULL;

    if(context->current_function)
    {
        ht = context->current_function->var_table;
    }
    else
    {
        // 全局变量，暂时没有实现
        // ht = context->var_table;
        return GM_FALSE;
    }

    gm_hashtable_put(ht, info->var_name, info);

    return GM_TRUE;
}

// 更新变量活跃区间
GM_LOCAL gm_bool_t update_var_info_range(ir_context_t *context,
    gm_char_t *name)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == name, GM_FALSE);

    gm_hashtable_t *ht = GM_NULL;
    if(context->current_function)
    {
        ht = context->current_function->var_table;
    }
    else
    {
        ht = context->var_table;
    }

    var_info *var = GM_NULL;
    gm_bool_t is_success = gm_hashtable_get(ht, name, &var);
    if(!is_success)
    {
        GM_DEBUG(IR_TAG, "var gm_hashtable_get fail\n");
        return GM_FALSE;
    }

    if(context->current_instr_index > var->last_use)
    {
        var->last_use = context->current_instr_index;
    }

    return GM_TRUE;
}

// 生成中间代码指令
GM_LOCAL ir_instruction* create_ir_instruction(ir_context_t *context, 
    IR_INSTRUCTION_TYPE type, gm_char_t *dst, gm_char_t *src1,
    gm_char_t *src2, gm_char_t *op_msg)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_instruction *instr = GM_NULL;
    instr = (ir_instruction*)ir_alloc(context, sizeof(ir_instruction));
    if(!instr)
    {
        GM_DEBUG(IR_TAG, "i ir_alloc fail\n");
        return GM_NULL;
    }

    instr->type = type;
    instr->dst = dst;
    instr->src1 = src1;
    instr->src2 = src2;
    instr->op_msg = op_msg;

    gm_list_init(&instr->list);

    return instr;
}

// 添加中间代码指令
GM_LOCAL gm_bool_t add_ir_instruction(ir_context_t *context,
    ir_instruction *head, ir_instruction *p)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == head, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    gm_list_insert_tail(&head->list, &p->list);

    // 每个变量都需要更新活跃区间
    if(IR_LABEL != p->type)
    {
        if(p->dst)  update_var_info_range(context, p->dst);
        if(p->src1) update_var_info_range(context, p->src1);
        if(p->src2) update_var_info_range(context, p->src2);
    }

    context->moudle->all_instr_counts++;
    context->current_instr_index++;
    context->current_function->local_instr_counts++;
    context->current_block->local_instr_counts++;

    return GM_TRUE;
}

// 创建基本块
GM_LOCAL ir_baisc_block* create_ir_basic_block(ir_context_t *context,
    gm_char_t *label)
{
    ir_baisc_block* block = GM_NULL;
    block = (ir_baisc_block*)ir_alloc(context, sizeof(ir_baisc_block));
    if(!block)
    {
        GM_DEBUG(IR_TAG, "b ir_alloc fail\n");
        return GM_NULL;
    }

    block->label = label;

    block->instr = create_ir_instruction(context, IR_NONE,
        GM_NULL, GM_NULL, GM_NULL, GM_NULL);
    gm_list_init(&block->list);

    return block;
}

// 添加基本块
GM_LOCAL gm_bool_t add_ir_basic_block(ir_context_t *context,
    ir_baisc_block *head, ir_baisc_block *p)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == head, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    gm_list_insert_tail(&head->list, &p->list);

    context->moudle->all_block_counts++;
    context->current_function->local_block_counts++;

    return GM_TRUE;
}

// 创建函数
GM_LOCAL ir_function* create_ir_function(ir_context_t *context,
    gm_char_t *func_name)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == func_name, GM_NULL);

    ir_function *f = (ir_function*)ir_alloc(context, sizeof(ir_function));
    if(!f)
    {
        GM_DEBUG(IR_TAG, "f ir_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)f, 0, sizeof(ir_function));
    f->func_name = func_name;

    f->entry_block = create_ir_basic_block(context, GM_NULL);
    gm_list_init(&f->list);

    return f;
}

// 添加函数
GM_LOCAL gm_bool_t add_ir_function(ir_context_t *context,
    ir_function *head, ir_function *p)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == head, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    gm_list_insert_tail(&head->list, &p->list);

    context->moudle->all_func_counts++;

    return GM_TRUE;
}

// 创建中间代码模块
GM_LOCAL ir_moudle* create_ir_moudle(ir_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);

    ir_moudle *m = (ir_moudle*)ir_alloc(context, sizeof(ir_moudle));
    if(!m)
    {
        GM_DEBUG(IR_TAG, "m ir_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)m, 0, sizeof(ir_moudle));
    m->func = create_ir_function(context, IR_MOUDLE_FUNC_NAME);
    if(!m->func)
    {
        GM_DEBUG(IR_TAG, "m->func ir_alloc fail\n");
        return GM_NULL;
    }

    return m;
}


// 中间代码生成的访问者入口
GM_LOCAL gm_bool_t ir_visit(astnode *node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_NULL);

    return astnode_visit(node, &g_ir_visitor, context);
}

// 中间代码生成遍历开始点
GM_LOCAL gm_bool_t ir_visit_start(ir_context_t *context)
{
    return ir_visit(context->root, (gm_void_t*)context);
}

// 访问容器节点
GM_LOCAL gm_bool_t ir_visit_container(ast_container_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_list_t *pos = GM_NULL;
    astnode *entry = GM_NULL;
    gm_bool_t is_success = GM_TRUE;

    // 遍历子节点
    gm_list_for_each(pos, &node->children)
    {
        entry = gm_list_entry(pos, astnode, list);
        if(entry)
        {
            is_success = ir_visit(entry, context);
            if(!is_success)
            {
                GM_DEBUG(IR_TAG, "ir_visit error\n");
                break;
            }
        }
    }

    return is_success;;
}

// 访问类型节点
GM_LOCAL gm_bool_t ir_visit_type(ast_type_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 访问标识符节点
GM_LOCAL gm_bool_t ir_visit_indentifier(ast_identifier_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 访问变量定义语句
GM_LOCAL gm_bool_t ir_visit_var_decl(ast_var_decl_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_context_t *ctx = (ir_context_t*)context;

    var_info *var = create_var_info(context, node->var_name->name,
        node->var_type->type_size, ctx->current_instr_index);

    gm_bool_t is_success = add_var_info(ctx, var);
    if(!is_success)
    {
        GM_DEBUG(IR_TAG, "add_var_info fail\n");
        return GM_FALSE;
    }

    // 生成栈空间分配指令
    ir_instruction *instr = create_ir_instruction(context, IR_ALLOCA, GM_NULL,
        node->var_name->name, GM_NULL, IR_ALLOCA_MSG);

    add_ir_instruction(ctx, ctx->current_block->instr ,instr);

    // 生成赋值指令
    if(node->init_value)
    {
        gm_bool_t is_success = ir_visit(node->init_value, context);
        if(!is_success)
        {
            GM_DEBUG(IR_TAG, "init expression visit fail\n");
            return GM_FALSE;
        }

        instr = create_ir_instruction(context, IR_ASSIGN,
            node->var_name->name, ctx->current_result,
            GM_NULL, IR_ASSIGN_MSG);
        if(!instr)
        {
            GM_DEBUG(IR_TAG, "create_ir_instruction fail\n");
            return GM_FALSE;
        }

        add_ir_instruction(ctx, ctx->current_block->instr, instr);
    }

    return GM_TRUE;
}

// 访问函数定义语句
GM_LOCAL gm_bool_t ir_visit_func_decl(ast_func_decl_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_context_t *ctx = (ir_context_t*)context;
    gm_size_t instr_counts = ctx->moudle->all_instr_counts;
    gm_size_t block_counts = ctx->moudle->all_block_counts;

    // 创建函数
    ir_function *f = create_ir_function(context, node->func_name->name);
    if(!f)
    {
        GM_DEBUG(IR_TAG, "create_ir_function fail\n");
        return GM_FALSE;
    }
    f->func_scope = node->func_scope;

    f->var_table = gm_hashtable_create(IR_HASH_BUCKET_SIZE, IR_HASH_POOL_SIZE);
    if(!f->var_table)
    {
        GM_DEBUG(IR_TAG, "f->var_table gm_hashtable_create fail\n");
        return GM_FALSE;
    }

    // 创建入口块
    gm_char_t *label = create_new_label(ctx);
    if(!label)
    {
        GM_DEBUG(IR_TAG, "create_new_label fail\n");
        return GM_FALSE;
    }

    ir_baisc_block * entry_block = create_ir_basic_block(ctx, label);
    if(!entry_block)
    {
        GM_DEBUG(IR_TAG, "create_ir_basic_block fail\n");
        return GM_FALSE;
    }

    add_ir_basic_block(ctx, f->entry_block, entry_block);

    // 创建新的上下文
    ctx->current_block = entry_block;
    ctx->current_function = f;

    // 生成函数标签指令
    ir_instruction *instr = create_ir_instruction(ctx, IR_LABEL,
        GM_NULL, entry_block->label, GM_NULL, IR_LABEL_MSG);

    add_ir_instruction(ctx, ctx->current_block->instr, instr);

    gm_bool_t is_success = GM_FALSE;
    // 访问函数参数
    if(node->params)
    {
        is_success = ir_visit(node->params, context);
        if(!is_success)
        {
            GM_DEBUG(IR_TAG, "functions params list visit fail\n");
            return GM_FALSE;
        }
    }

    // 访问函数体
    if(node->body)
    {
        is_success = ir_visit(node->body, context);
        if(!is_success)
        {
            GM_DEBUG(IR_TAG, "function body visit fail\n");
            return GM_FALSE;
        }
    }

    // 记录指令个数
    f->local_instr_counts = ctx->moudle->all_instr_counts - instr_counts;
    f->local_block_counts = ctx->moudle->all_block_counts - block_counts;

    add_ir_function(ctx, ctx->moudle->func, f);

    ctx->current_block = GM_NULL;
    ctx->current_function = ctx->moudle->func;

    return GM_TRUE;
}

// 访问 return 语句
GM_LOCAL gm_bool_t ir_visit_return_stmt(ast_return_stmt_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_instruction *instr = GM_NULL;
    ir_context_t *ctx = (ir_context_t*)context;

    // 返回值不为空
    if(node->expr)
    {
        // 遍历返回值表达式
        gm_bool_t is_success = ir_visit(node->expr, context);
        if(!is_success)
        {
            GM_DEBUG(IR_TAG, "return expression visit fail\n");
            return GM_FALSE;
        }

        instr = create_ir_instruction(ctx, IR_RETURN, GM_NULL, 
            ctx->current_result, GM_NULL, IR_RETURN_MSG);

        add_ir_instruction(ctx, ctx->current_block->instr, instr);
    }
    else
    {
        instr = create_ir_instruction(ctx, IR_RETURN,
            GM_NULL, GM_NULL, GM_NULL, IR_RETURN_MSG);

        add_ir_instruction(ctx, ctx->current_block->instr, instr);
    }

    return GM_TRUE;
}

// 访问 if 语句
GM_LOCAL gm_bool_t ir_visit_if_stmt(ast_if_stmt_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 访问一元表达式，未实现
GM_LOCAL gm_bool_t ir_visit_unary_expr(ast_unary_expr_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 访问二元表达式，部分实现
GM_LOCAL gm_bool_t ir_visit_binary_expr(ast_binary_expr_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    // 访问左操作数
    gm_bool_t is_success = ir_visit(node->left, context);
    if(!is_success)
    {
        GM_DEBUG(IR_TAG, "left operand visit fail\n");
        return GM_FALSE;
    }
    ir_context_t *ctx = (ir_context_t*)context;
    gm_char_t *left_result = ctx->current_result;

    // 访问右操作数
    is_success = ir_visit(node->right, context);
    if(!is_success)
    {
        GM_DEBUG(IR_TAG, "left operand visit fail\n");
        return GM_FALSE;
    }
    gm_char_t *right_result = ctx->current_result;

    // 计算操作符，可考虑用数组查表优化
    gm_char_t *op_str = GM_NULL;
    switch (node->op)
    {
        case OP_ADD:
            op_str = IR_ADD_MSG;
            break;
        case OP_SUB:
            op_str = IR_SUB_MSG;
            break;
        case OP_MUL:
            op_str = IR_MUL_MSG;
            break;
        case OP_DIV:
            op_str = IR_DIV_MSG;
            break;
        case OP_ASSIGN:
            op_str = IR_ASSIGN_MSG;
            break;
        default:
            break;
    }

    // 生成二元表达式指令
    if(!op_str)
    {
        GM_DEBUG(IR_TAG, "operator is unsupport\n");
        return GM_FALSE;
    }

    ir_instruction *instr = GM_NULL;
    if(!GM_STRCMP(op_str, IR_ASSIGN_MSG))
    {
        instr = create_ir_instruction(ctx, IR_ASSIGN,
            left_result, right_result, GM_NULL, IR_ASSIGN_MSG);
        if(!instr)
        {
            GM_DEBUG(IR_TAG, "create_ir_instruction fail\n");
            return GM_FALSE;
        }
        ctx->current_result = left_result;
    }
    else
    {
        gm_char_t *temp_result = create_new_temp_var(ctx);
        if(!temp_result)
        {
            GM_DEBUG(IR_TAG, "create_new_temp_var fail\n");
            return GM_FALSE;
        }

        var_info *temp_var = create_var_info(ctx, temp_result,
            4, ctx->current_instr_index);
        if(!temp_var)
        {
            GM_DEBUG(IR_TAG, "create_var_info fail\n");
            return GM_FALSE;
        }

        is_success = add_var_info(ctx, temp_var);
        if(!is_success)
        {
            GM_DEBUG(IR_TAG, "add_var_info fail\n");
            return GM_FALSE;
        }

        instr = create_ir_instruction(ctx, IR_BINARY_OP,
            temp_result, left_result, right_result, op_str);
        if(!instr)
        {
            GM_DEBUG(IR_TAG, "create_ir_instruction fail\n");
            return GM_FALSE;
        }
        ctx->current_result = temp_result;
    }

    add_ir_instruction(ctx, ctx->current_block->instr, instr);

    return GM_TRUE;
}

// 访问变量引用节点
GM_LOCAL gm_bool_t ir_visit_var_ref(ast_var_ref_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_context_t *ctx = (ir_context_t*)context;

    ctx->current_result = node->var->name;

    return GM_TRUE;
}

// 访问函数调用节点，未实现
GM_LOCAL gm_bool_t ir_visit_func_call(ast_func_call_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    return GM_TRUE;
}

// 访问常量表达式
GM_LOCAL gm_bool_t ir_visit_literal_expr(ast_literal_expr_node* node, gm_void_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == node, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_context_t *ctx = (ir_context_t*)context;

    ctx->current_result = node->text;

    return GM_TRUE;
}

// 打印中间代码指令结果
GM_LOCAL gm_bool_t ir_instruction_print(ir_instruction *instr,
    ir_output_print print, gm_file_buffer_t *fb)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == instr, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == print, GM_FALSE);

    switch (instr->type)
    {
        case IR_LABEL:
            print(fb, "  %s:\n", instr->src1);
            break;

        case IR_ALLOCA:
            print(fb, "    %s %s\n", IR_ALLOCA_MSG, instr->src1);
            break;

        case IR_ASSIGN:
            print(fb, "    %s = %s\n", instr->dst, instr->src1);
            break;

        case IR_BINARY_OP:
            print(fb, "    %s = %s %s %s\n", instr->dst,
                instr->src1, instr->op_msg, instr->src2);
            break;
        case IR_RETURN:
            print(fb, "    %s %s\n", IR_RETURN_MSG, instr->src1);
            break;

        default:
            return GM_FALSE;
    }

    return GM_TRUE;
}

// 输出到屏幕，fb 不用是为了与文件缓冲区统一成函数指针用法
GM_LOCAL gm_bool_t ir_output_to_screen(gm_file_buffer_t *fb,
    GM_CONST gm_char_t *format, ...)
{
    va_list args = GM_NULL;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    return GM_TRUE;
}

// 打印中间代码信息
GM_PUBLIC gm_bool_t ir_output(ir_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    gm_list_t *pos1 = GM_NULL;
    gm_list_t *pos2 = GM_NULL;
    gm_list_t *pos3 = GM_NULL;
    ir_function *func = GM_NULL;
    ir_baisc_block *block = GM_NULL;
    ir_instruction *instr = GM_NULL;
    ir_output_print print = GM_NULL;

    gm_file_buffer_t *fb = GM_NULL;

    // 输出到指定文件
    if(context->output_file_name)
    {
        print = gm_file_buffer_write;   // 文件缓冲区写函数
        fb = gm_file_buffer_create(context->output_file_name,
            FILE_WRITE_ONLY, FILE_BUFF_SIZE);
        gm_file_buffer_open(fb);
    }
    // 否则指定为标准输出
    else
    {
        print = ir_output_to_screen;
    }

    print(fb, "IR code begin:\n\n");

    gm_list_for_each(pos1, &(context->moudle->func->list))
    {
        func = gm_list_entry(pos1, ir_function, list);

        print(fb, "FUNCTION: %s\n", func->func_name);

        gm_list_for_each(pos2, &(func->entry_block->list))
        {
            block = gm_list_entry(pos2, ir_baisc_block, list);

            // print(fb, "  %s:\n", block->label);
            gm_list_for_each(pos3, &(block->instr->list))
            {
                instr = gm_list_entry(pos3, ir_instruction, list);
                ir_instruction_print(instr, print, fb);
            }
        }
    }

    print(fb, "\nIR code end\n");

    // 打印统计信息
    print(fb, "\nIR info:\n");
    print(fb, "all_func_counts: %d\n", context->moudle->all_func_counts);
    print(fb, "all_block_counts: %d\n", context->moudle->all_block_counts);
    print(fb, "all_instr_counts: %d\n", context->moudle->all_instr_counts);
    print(fb, "gloabl_var_counts: %d\n", context->moudle->gloabl_var_counts);
    print(fb, "temp_var_counts: %d\n", context->temp_var_counts);
    print(fb, "temp_label_counts: %d\n", context->temp_label_counts);

    // 销毁文件缓冲区
    if(fb)
    {
        GM_DEBUG(IR_TAG, "IR Code output to '%s'\n", context->output_file_name);
        gm_file_buffer_destroy(fb);
    }

    return GM_TRUE;
}

// 初始化中间代码上下文
GM_PUBLIC ir_context_t* ir_create(astnode *root, gm_char_t *name)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == root, GM_NULL);

    ir_context_t *ctx = (ir_context_t*)GM_MALLOC(sizeof(ir_context_t));
    if(!ctx)
    {
        GM_DEBUG(IR_TAG, "ctx GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)ctx, 0, sizeof(ir_context_t));

    ctx->ir_pool = gm_region_create(REGION_SIZE);
    if(!ctx->ir_pool)
    {
        GM_DEBUG(IR_TAG, "ctx->ir_pool gm_region_create fail\n");
        GM_FREE(ctx);
        return GM_NULL;
    }

    ctx->moudle = create_ir_moudle(ctx);
    if(!ctx->moudle)
    {
        GM_DEBUG(IR_TAG, "ctx->moudle create_ir_moudle fail\n");
        GM_FREE(ctx);
        return GM_NULL;
    }

    ctx->var_table = gm_hashtable_create(32, 1024);
    if(!ctx->var_table)
    {
        GM_DEBUG(IR_TAG, "ctx->var_table gm_hashtable_create fail\n");
        GM_FREE(ctx);
        return GM_NULL;
    }

    ctx->root = root;
    ctx->output_file_name = name;
    ctx->visitor = &g_ir_visitor;
    ctx->current_function = ctx->moudle->func;

    return ctx;
}

// 中间代码生成主流程
GM_PUBLIC gm_bool_t ir_generate(ir_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);
    GM_DEBUG(IR_TAG, "start\n");

    gm_bool_t is_success = GM_FALSE;

    is_success = ir_visit_start(context);
    if(!is_success)
    {
        GM_DEBUG(IR_TAG, "ir_visit error\n");
    }
    else
    {
        GM_DEBUG(IR_TAG, "IR Code Generate success!\n\n");
        ir_output(context);
    }

    GM_DEBUG(IR_TAG, "finish\n");

    return is_success;
}

// 销毁中间代码上下文
GM_PUBLIC gm_bool_t ir_destroy(ir_context_t *context)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == context, GM_FALSE);

    ir_function *func = GM_NULL;
    gm_list_t *pos = GM_NULL;

    gm_list_for_each(pos, &context->moudle->func->list)
    {
        func = gm_list_entry(pos, ir_function, list);
        if(func && func->var_table)
        {
            gm_hashtable_destroy(func->var_table);
        }
    }

    if(context->var_table) gm_hashtable_destroy(context->var_table);
    if(context->ir_pool) gm_region_destroy(context->ir_pool);

    GM_FREE(context);

    return GM_FALSE;
}
