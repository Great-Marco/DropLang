
// 执行整个预处理过程
#include "preprocessor.h"

GM_LOCAL ppcs_context_t *g_ppcs_context = GM_NULL;

// 1、每行中第一个有效字符是预处理关键字时就需要做条件编译，宏定义
// 2、如果不是，那就不需要做，同时每行都要做宏展开
// 3、如果遇到注释符号//，那么直接跳过该行后续字符识别和处理
// 4、做宏展开时，遇到字符串类型，以双引号开头的跳过，直到遇到双引号，才继续识别
// 5、具体提取词法时，从每行中逐次提取一个单词，单词种类分常数，标识符，字符串和标点符号


GM_LOCAL file_read_buff_t* file_read_buff_create(gm_char_t *name,
    gm_size_t buff_size)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);

    file_read_buff_t *frb = GM_NULL;

    frb = (file_read_buff_t*)GM_MALLOC(sizeof(file_read_buff_t));
    if(GM_NULL == frb)
    {
        GM_DEBUG(PPCS_TAG, "frb GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)frb, 0, sizeof(file_read_buff_t));

    frb->buff = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * buff_size);
    if(GM_NULL == frb->buff)
    {
        GM_DEBUG(PPCS_TAG, "frb->buff GM_MALLOC fail\n");
        GM_FREE(frb);
        return GM_NULL;
    }

    frb->name = name;
    frb->capacity = buff_size;

    return frb;
}

GM_LOCAL gm_bool_t file_read_buff_open(file_read_buff_t *frb)
{
    GM_PARAM_CHECK(GM_NULL == frb, GM_FALSE);

    if(frb->is_open)
    {
        return GM_TRUE;
    }

    frb->handle = fopen(frb->name, "rb");
    if(GM_NULL == frb->handle)
    {
        GM_DEBUG(PPCS_TAG, "frb->handle fopen fail\n");
        return GM_FALSE;
    }

    frb->is_open = GM_TRUE;

    return GM_TRUE;
}

GM_LOCAL gm_bool_t file_read_buff_close(file_read_buff_t *frb)
{
    GM_PARAM_CHECK(GM_NULL == frb, GM_FALSE);

    if(frb->is_open)
    {
        fclose(frb->handle);
        return GM_TRUE;
    }

    return GM_FALSE;
}


GM_LOCAL gm_bool_t file_read_buff_fill(file_read_buff_t *frb)
{
    GM_PARAM_CHECK(GM_NULL == frb, GM_FALSE);

    if(frb->reach_eof || GM_FALSE == frb->is_open)
    {
        return GM_FALSE;
    }

    gm_size_t read_bytes = 0;
    read_bytes = fread(frb->buff, sizeof(gm_char_t),frb->capacity, frb->handle);
    if(read_bytes == 0)
    {
        // 到达文件末尾了
        frb->reach_eof = GM_TRUE;
    }

    frb->pos = 0;
    frb->size = read_bytes;

    return GM_TRUE;
}

GM_LOCAL gm_bool_t file_read_buff_destroy(file_read_buff_t *frb)
{
    GM_PARAM_CHECK(GM_NULL == frb, GM_FALSE);

    file_read_buff_close(frb);
    GM_FREE(frb->buff);
    GM_FREE(frb);
    frb = GM_NULL;

    return GM_TRUE;
}


logical_line_t* logical_line_create(gm_size_t capacity)
{
    logical_line_t *lp = GM_NULL;
    lp = (logical_line_t*)GM_MALLOC(sizeof(logical_line_t));
    if(GM_NULL == lp)
    {
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)lp, 0, sizeof(logical_line_t));

    lp->buff = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * capacity);
    if(GM_NULL == lp->buff)
    {
        GM_DEBUG(PPCS_TAG, "lp->buff GM_MALLOC fail\n");
        GM_FREE(lp);
        return GM_NULL;
    }

    lp->capacity = capacity;

    return lp;
}

gm_bool_t logical_line_destroy(logical_line_t *lp)
{
    GM_PARAM_CHECK(GM_NULL == lp, GM_FALSE);

    GM_FREE(lp->buff);
    GM_FREE(lp);

    return GM_TRUE;
}

gm_bool_t logical_line_buff_realloc(logical_line_t *lp)
{
    GM_PARAM_CHECK(GM_NULL == lp, GM_FALSE);

    gm_char_t *buff = GM_NULL;
    lp->capacity *= 2;
    buff = (gm_char_t*)GM_REALLOC(lp->buff, lp->capacity);
    if(GM_NULL == buff)
    {
        GM_DEBUG(PPCS_TAG, "buff GM_REALLOC fail\n");
        return GM_FALSE;
    }

    lp->buff = buff;
    return GM_TRUE;
}


GM_LOCAL gm_bool_t ppcs_write_string_result(gm_file_buffer_t *fb,
    gm_char_t *buff, gm_int32_t len)
{
    return gm_file_buffer_write_string(fb, buff, len);
}

GM_LOCAL gm_void_t* ppcs_alloc(gm_size_t size)
{
    return gm_region_alloc(g_ppcs_context->ppcs_pool, size);
}

GM_LOCAL gm_char_t* ppcs_strdup(gm_char_t *src, gm_size_t len)
{
    gm_char_t *dst = GM_NULL;
    dst = (gm_char_t*)ppcs_alloc(sizeof(gm_char_t)*(len + 1));
    GM_MEMCPY((gm_void_t*)dst, src, len);
    dst[len] = 0;

    return dst;
}

GM_LOCAL gm_bool_t ppcs_is_direct_prefix(gm_char_t ch)
{
    return ch == '#';
}


GM_LOCAL gm_bool_t ppcs_is_num_prefix(gm_char_t ch)
{
    return ch >= '0' && ch <= '9';
}

GM_LOCAL gm_bool_t ppcs_is_identify_prefix(gm_char_t ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch == '_');
}


gm_bool_t ppcs_skip_redundant_space(logical_line_t *lp)
{
    GM_PARAM_CHECK(GM_NULL == lp, GM_FALSE);

    // 跳过多余的空白
    for(; lp->pos < lp->size &&
        lp->buff[lp->pos] == ' ';
        lp->pos++);

    return GM_TRUE;
}


GM_LOCAL gm_bool_t ppcs_handle_number(gm_char_t *buff )
{
    // 遇到空格后直接跳过，因为根本不需要完全识别出数字
    // 那是编译阶段词法分析的事情


}

// 识别一个标识符，返回长度
GM_LOCAL gm_size_t ppcs_handle_Identify(gm_char_t *buff,
    gm_size_t buff_size)
{
    GM_PARAM_CHECK(GM_NULL == buff, 0);


    // 识别出标识符前缀
    if(GM_FALSE == ppcs_is_identify_prefix(buff[0]))
    {
        return 0;
    }

    // 检查后续字符
    for(gm_size_t len = 1; len < buff_size; len++)
    {
        // 找到第一个非标识符语法的字符
        if(!(ppcs_is_identify_prefix(buff[len])
            || ppcs_is_num_prefix(buff[len])))
        {
            return len;
        }
    }

    // 没有找到，说明剩余字符都符合标识符语法
    return buff_size;
}


// 写入n个换行符
gm_bool_t ppcs_write_newlines(gm_file_buffer_t *fb, gm_size_t n)
{
    GM_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    for(gm_size_t i = 0; i < n; i++)
    {
        ppcs_write_string_result(fb, "\n", 1);
    }

    return GM_TRUE;
}

// 处理嵌套宏展开
GM_LOCAL gm_bool_t handle_expand_nested_macro(ppcs_context_t *ppcs,
    gm_char_t *buff, gm_size_t len)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    // TODO: 这里先直接展开，不处理嵌套宏，实际上需要把展开的宏
    // 逆序压栈，然后取栈顶，查宏表，为空，就写入目标文件，不为空就继续
    // 展开，逆序压栈，取顶，查宏表，循环直到栈为空。宏展开时需要区分token
    ppcs_write_string_result(ppcs->fb_write, buff, len);

    return GM_TRUE;
}


gm_bool_t handle_expand_macro(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    // 遍历当前行，然后不断识别出一个个标识符，对标识符进行查宏表，进行替换
    // 注意字符串双引号中的标识符不需要进行宏替换

    gm_size_t len = 0;
    gm_size_t start = 0;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;

    gm_bool_t in_char = GM_FALSE;
    gm_bool_t in_string = GM_FALSE;


    // 可以把多余的空格写回源文件
    if(ppcs->lp->pos > 0 && cond_compile_is_acitve(ppcs->cond))
    {
        ppcs_write_string_result(ppcs->fb_write, ppcs->lp->buff, ppcs->lp->pos);
    }

    gm_char_t ch = 0;
    for(gm_size_t pos = ppcs->lp->pos; pos < size; pos++)
    {
        ch = buff[pos];

        // 处理字符串
        if (ch == '"' && !in_char)
        {
            if(!in_string)
            {
                start = pos;  //  记录开始下标
            }
            in_string = !in_string;
            if(!in_string)
            {
                // 结束字符串，长度为pos - start;包含双引号
                ppcs_write_string_result(ppcs->fb_write, buff+start, pos-start+1);
            }
            continue;
        }

        // 处理字符常量
        if (ch == '\'' && !in_string)
        {
            if(!in_char)
            {
                start = pos;  //  记录开始下标
            }
            in_char = !in_char;
            if(!in_char)
            {
                // 结束字符串，长度为pos - start;包含单引号
                ppcs_write_string_result(ppcs->fb_write, buff+start, pos-start+1);
            }
            continue;
        }

        // 字符串和字符常量不进行宏展开
        if(in_string || in_char)
        {
            continue;
        }

        // 识别标识符
        if(ppcs_is_identify_prefix(ch))
        {
            len = ppcs_handle_Identify(buff+pos, size-pos);
            // 暂存一个字符作为结束符
            macro_node *node = GM_NULL;
            gm_bool_t status = GM_FALSE;
            gm_char_t tmp = buff[pos+len];
            buff[pos+len] = 0;
            status = get_macro_value(ppcs->macro_table, buff+pos, &node);
            if(status)
            {
                // 查找到宏，需要替换，注意嵌套宏展开
                handle_expand_nested_macro(ppcs, node->value, node->value_len);
            }
            else
            {
                // 不是宏，而是常规标识符
                ppcs_write_string_result(ppcs->fb_write, buff+pos, len);
            }
            buff[pos+len] = tmp; // 还原后面的字符
            pos += len-1;
        }
        else
        {
            // 不属于标识符，跳过宏展开，直接写入
            ppcs_write_string_result(ppcs->fb_write, buff+pos, 1);
        }
    }

    return GM_TRUE;
}

gm_bool_t handle_directive_indclude(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_NULL);

    // 待扩展，先空实现

    return GM_TRUE;
}


// 处理宏定义
gm_bool_t handle_directive_define(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;

    if(GM_FALSE == cond_compile_is_acitve(ppcs->cond))
    {
        return GM_TRUE;
    }

    // 识别出第一个标识符宏名称，识别不到就是语法错误
    gm_size_t len = ppcs_handle_Identify(buff+pos, size - pos);
    if(0 == len)
    {
        GM_DEBUG(PPCS_TAG, "ppcs_handle_Identify fail\n");
        return GM_FALSE;
    }

    // 复制该字符串
    gm_char_t *ident = ppcs_strdup(buff+pos, len);

    // 查找宏表中的值，能够查到就是重定义了
    macro_node *macro = GM_NULL;
    gm_bool_t status = get_macro_value(ppcs->macro_table, ident, &macro);
    if(status)
    {
        // 宏重定义
        GM_DEBUG(PPCS_TAG, "macro %s is define at line %d\n", ident, macro->line);
        return GM_FALSE;
    }

    // 继续查看后面剩余字符是否有内容，有就需要添加到宏表中
    pos += len;
    ppcs->lp->pos = pos;
    // 先跳过多余的空格
    ppcs_skip_redundant_space(ppcs->lp);

    pos = ppcs->lp->pos;
    
    gm_char_t *value = GM_NULL;
    // 每行最后一个是 '\n'
    if(pos < size)
    {
        // 宏定义的值有内容
        len = size - pos;
        value = ppcs_strdup(buff+pos, len);
    }

    macro = (macro_node*)ppcs_alloc(sizeof(macro_node));
    macro->line = ppcs->lp->line_start;
    macro->value = value;
    macro->value_len = len;

    add_macro(ppcs->macro_table, ident, macro);

    return GM_TRUE;
}

// 处理宏定义
gm_bool_t handle_directive_undef(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;

    if (GM_FALSE == cond_compile_is_acitve(ppcs->cond))
    {
        return GM_TRUE;
    }

    // 识别出第一个标识符宏名称，识别不到就是语法错误
    gm_size_t len = ppcs_handle_Identify(buff+pos, size - pos);
    if(0 == len)
    {
        GM_DEBUG(PPCS_TAG, "ppcs_handle_Identify fail\n");
        return GM_FALSE;
    }

    if(pos+len != size)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] expect only one identify", ppcs->lp->line_start);
        return GM_FALSE;
    }

    gm_char_t temp = buff[pos+len];
    buff[pos+len] = 0;
    remove_macro(ppcs->macro_table, buff+pos);
    buff[pos+len] = temp;

    return GM_TRUE;
}




// 简单处理，只能识别整型常量
gm_bool_t handle_const_expr(gm_char_t *buff, gm_size_t size, gm_bool_t *value)
{
    GM_PARAM_CHECK(GM_NULL == buff, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == value, GM_FALSE);


    // 最高位是数字0，整型常量语法错误
    if(buff[0] == '0' && size > 1)
    {
        return GM_FALSE;
    }

    for(gm_size_t i = 0; i < size; i++)
    {
        // 中间存在非数字字符就是语法错误了
        if(GM_FALSE == ppcs_is_num_prefix(buff[i]))
        {
            return GM_FALSE;
        }
    }

    // 数字合法，只需要判断最高位是否为0
    *value = (buff[0] != '0');

    return GM_TRUE;
}

gm_bool_t handle_identify_expr(macro_t *macro, gm_char_t *buff,
    gm_size_t size, gm_bool_t *value)
{
    GM_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == buff, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == value, GM_FALSE);


    // 识别出标识符
    if(GM_FALSE == ppcs_is_identify_prefix(buff[0]))
    {
        return GM_FALSE;    // 语法错误
    }

    gm_size_t len = ppcs_handle_Identify(buff, size);

    // 从宏表中查看该标识符是否定义

    macro_node *node = GM_NULL;
    gm_char_t tmp = buff[len];
    buff[len] = 0;
    *value = get_macro_value(macro, buff, &node);

    buff[len] = tmp;    // 恢复原值

    return GM_TRUE;
}


gm_bool_t handle_directive_ifdef(ppcs_context_t *ppcs)
{
    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;
    gm_bool_t value = GM_FALSE;
    gm_bool_t status = GM_FALSE;

    status = handle_identify_expr(ppcs->macro_table,
        buff + pos, size-pos, &value);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] expect a identify\n",
            ppcs->lp->line_start);
        return GM_FALSE;
    }

    // 当前块活跃且表达式为真，后面代码块才为真
    status = cond_compile_current_is_active(ppcs->cond);
    gm_bool_t is_active = status && value;
    status = cond_compile_push_node(ppcs->cond, COND_IFDEF,
        ppcs->lp->line_start, is_active, value, GM_FALSE);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "cond_compile_push_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}

gm_bool_t handle_directive_ifndef(ppcs_context_t *ppcs)
{
    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;
    gm_bool_t value = GM_FALSE;
    gm_bool_t status = GM_FALSE;

    status = handle_identify_expr(ppcs->macro_table,
        buff+pos, size-pos, &value);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] expect a identify\n",
            ppcs->lp->line_start);
        return GM_FALSE;
    }

    // 当前块活跃且表达式为假，后面代码块才为真
    status = cond_compile_current_is_active(ppcs->cond);
    gm_bool_t is_active = status && (!value);
    status = cond_compile_push_node(ppcs->cond, COND_IFDEF,
        ppcs->lp->line_start, is_active, !value, GM_FALSE);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "cond_compile_push_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}


gm_bool_t handle_directive_if(ppcs_context_t *ppcs)
{
    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;
    gm_bool_t status = GM_FALSE;
    gm_bool_t value = GM_FALSE;

    // if 后面表达式支持常量和宏是否定义
    if(ppcs_is_identify_prefix(buff[pos]))
    {
        status = handle_identify_expr(ppcs->macro_table,
            buff + pos, size-pos, &value);
    }
    else
    {
        // 非标识符前缀的，按照常量表达式计算
        status = handle_const_expr(buff+pos, size-pos, &value);
    }
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] expect a expression\n",
            ppcs->lp->line_start);
        return GM_FALSE;
    }
    
    // 当前块活跃且表达式为真，后面代码块才为真
    status = cond_compile_current_is_active(ppcs->cond);
    gm_bool_t is_active = status && value;
    status = cond_compile_push_node(ppcs->cond, COND_IF,
        ppcs->lp->line_start, is_active, value, GM_FALSE);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "cond_compile_push_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}


gm_bool_t handle_directive_elif(ppcs_context_t *ppcs)
{
    cond_compile_node *top = cond_compile_get_top(ppcs->cond);
    if(GM_NULL == top)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] no match #if\n", ppcs->lp->line_start);
        return GM_FALSE;
    }

    if (top->type != COND_IF && top->type != COND_IFDEF &&
        top->type != COND_IFNDEF && top->type != COND_ELIF)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] #elif is invalid\n", ppcs->lp->line_start);
        return GM_FALSE;
    }

    if(top->in_else_branch)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] #elif is not allow after #else at line[%d]\n",
            ppcs->lp->line_start, top->line);
        return GM_FALSE;
    }

    // 如果已经有活跃块，则该#elif块不活跃
    top->type = COND_ELIF;
    top->line = ppcs->lp->line_start;
    if(top->seen_true)
    {
        top->is_active = GM_FALSE;
        return GM_TRUE;
    }

    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;
    gm_bool_t value = GM_FALSE;
    gm_bool_t status = GM_FALSE;
    // elif 后面表达式支持常量和宏是否定义
    if(ppcs_is_identify_prefix(buff[pos]))
    {
        status = handle_identify_expr(ppcs->macro_table,
            buff + pos, size-pos, &value);
    }
    else
    {
        // 非标识符前缀的，按照常量表达式计算
        status = handle_const_expr(buff+pos, size-pos, &value);
    }

    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] expect a expression\n",
            ppcs->lp->line_start);
        return GM_FALSE;
    }

    // 判断当前代码块分支是否活跃
    status = cond_compile_current_is_active(ppcs->cond);
    top->is_active = !status && value;
    top->seen_true = value;

    return GM_TRUE;
}


gm_bool_t handle_directive_else(ppcs_context_t *ppcs)
{
    cond_compile_node *top = cond_compile_get_top(ppcs->cond);
    if(GM_NULL == top)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] no match #if\n", ppcs->lp->line_start);
        return GM_FALSE;
    }

    if (top->type != COND_IF && top->type != COND_IFDEF &&
        top->type != COND_IFNDEF && top->type != COND_ELIF)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] #else is invalid\n", ppcs->lp->line_start);
        return GM_FALSE;
    }

    if(top->in_else_branch)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] #else is repeat at line[%d]\n",
            ppcs->lp->line_start, top->line);
        return GM_FALSE;
    }

    // 如果已经有活跃块，则该#else块不活跃
    top->type = COND_ELSE;
    top->in_else_branch = GM_TRUE;
    top->line = ppcs->lp->line_start;
    if(top->seen_true)
    {
        top->is_active = GM_FALSE;
        return GM_TRUE;
    }

    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;

    // 最后一个不是换行符，说明语法错误
    if(pos != size)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] expect a #else expr\n",
            ppcs->lp->line_start);
        return GM_FALSE;
    }
    
    gm_bool_t is_active = cond_compile_current_is_active(ppcs->cond);
    top->is_active = !is_active;
    top->seen_true = GM_TRUE;

    return GM_TRUE;
}


gm_bool_t handle_directive_endif(ppcs_context_t *ppcs)
{
    cond_compile_node *top = cond_compile_get_top(ppcs->cond);
    if(GM_NULL == top)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] #endif is invalid\n",
            ppcs->lp->line_start);
        return GM_FALSE;
    }


    gm_size_t pos = ppcs->lp->pos;
    gm_size_t size = ppcs->lp->size;
    gm_char_t *buff = ppcs->lp->buff;

    // 最后一个不是换行符，说明语法错误
    if(pos != size)
    {
        GM_DEBUG(PPCS_TAG, "error: at line[%d] #endif is invalid",
            ppcs->lp->line_start);
        return GM_FALSE;
    }

    gm_bool_t status = cond_compile_pop_node(ppcs->cond);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "cond_compile_pop_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}



gm_bool_t handle_directive_by_type(ppcs_context_t *ppcs, DIR_TYPE_E type)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    gm_bool_t status = GM_FALSE;

    // 可优化为函数指针表，一个type对应一个函数，在查找到type后执行
    switch (type)
    {
        case DIR_DEFINE:
            status = handle_directive_define(ppcs);
            break;
        case DIR_UNDEF:
            status = handle_directive_undef(ppcs);
            break;
        case DIR_IF:
            status = handle_directive_if(ppcs);
            break;
        case DIR_ELIF:
            status = handle_directive_elif(ppcs);
            break;
        case DIR_ELSE:
            status = handle_directive_else(ppcs);
            break;
        case DIR_IFDEF:
            status = handle_directive_ifdef(ppcs);
            break;
        case DIR_IFNDEF:
            status = handle_directive_ifndef(ppcs);
            break;
        case DIR_ENDIF:
            status = handle_directive_endif(ppcs);
            break;
        case DIR_INCLUDE:
            status = handle_directive_indclude(ppcs);
            break;
        
        default:
            break;
    }


    return status;
}


gm_bool_t handle_directive(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    gm_size_t len = 0;
    gm_size_t pos = ppcs->lp->pos;
    gm_char_t *buff = ppcs->lp->buff;
    gm_size_t size = ppcs->lp->size;

    // 跳过多余的空白
    ppcs_skip_redundant_space(ppcs->lp);
    pos = ppcs->lp->pos;

    // 识别出一个标识符token
    if(GM_FALSE == ppcs_is_identify_prefix(buff[pos]))
    {
        // 语法错误，不是预处理指令
        GM_DEBUG(PPCS_TAG, "expect a directive\n");
        return GM_FALSE;
    }
    else
    {
        len = ppcs_handle_Identify(buff+pos, size - pos);
    }

    // 判断token的预处理类型
    DIR_TYPE_E type = check_directive_keyword(buff+pos, len);
    if(DIR_NONE == type)
    {
        GM_DEBUG(PPCS_TAG, "expect a directive\n");
        return GM_FALSE;
    }

    ppcs->lp->pos += len;

    // 跳过多余的空格
    ppcs_skip_redundant_space(ppcs->lp);

    // 执行对应类型的指令
    gm_bool_t status = handle_directive_by_type(ppcs, type);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "handle_directive_by_type fail\n");
    }

    return status;
}


GM_LOCAL gm_char_t get_next_char(file_read_buff_t *frb)
{
    GM_PARAM_CHECK(GM_NULL == frb, EOF);

    if(frb->pos >= frb->size)
    {
        file_read_buff_fill(frb);
    }

    if(frb->pos >= frb->size)
    {
        return EOF;
    }

    return frb->buff[frb->pos++];
}

GM_LOCAL gm_char_t peek_char(file_read_buff_t *frb)
{
    GM_PARAM_CHECK(GM_NULL == frb, EOF);

    if(frb->pos >= frb->size)
    {
        file_read_buff_fill(frb);
    }

    if(frb->pos >= frb->size)
    {
        return EOF;
    }

    return frb->buff[frb->pos];
}


gm_bool_t handle_line_continuation(ppcs_context_t *ppcs, gm_char_t ch)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    if(ch == '\\' && !ppcs->state.in_comment
        && !ppcs->state.in_char && !ppcs->state.in_string)
    {
        get_next_char(ppcs->frb_read); // 消耗换行符

        ppcs->state.in_continuation = GM_TRUE;
        return GM_TRUE;
    }

    return GM_FALSE;
}



gm_bool_t handle_comment(ppcs_context_t *ppcs, gm_char_t ch, gm_char_t *output)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    if(ppcs->state.in_comment)
    {
        // 在多行注释中
        if(ch == '*' && peek_char(ppcs->frb_read) == '/')
        {
            // 注释结束
            get_next_char(ppcs->frb_read);

            ppcs->state.in_comment = GM_FALSE;
            *output = ' ';
            return GM_FALSE;
        }
        else
        {
            // 注释内容，直接跳过，不输出
            if(ch == '\n')
            {
                ppcs->lp->line_end++;
            }
            *output = ' ';
            return GM_TRUE;
        }
    }
    else if((!ppcs->state.in_string && !ppcs->state.in_char))
    {
        if(ch == '/' && peek_char(ppcs->frb_read) == '/')
        {
            // 单行注释
            get_next_char(ppcs->frb_read);

            // 跳过直到行尾
            for(gm_char_t next = 0; 1; get_next_char(ppcs->frb_read))
            {
                next = peek_char(ppcs->frb_read);
                if (next == EOF || next == '\n' || next == '\r')
                {
                    break;
                }
            }
            *output = ' ';  // 注释替换为空格
            ppcs->state.in_comment = GM_FALSE;
            return GM_FALSE;
        }
        else if (ch == '/' && peek_char(ppcs->frb_read) == '*')
        {
            // 多行注释开始
            ppcs->state.in_comment = GM_TRUE;
            get_next_char(ppcs->frb_read);  // 消耗'*'
            *output = ' ';  // 用空格替换
            return GM_TRUE;
        }
    }

    return GM_FALSE;        // 不是注释
}

// 更新字符串/字符状态
gm_bool_t update_context_state(ppcs_context_t *ppcs, gm_char_t ch)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    if (!ppcs->state.in_comment)
    {
        if (ch == '"' && !ppcs->state.in_char)
        {
            ppcs->state.in_string = !ppcs->state.in_string;
        }
        else if (ch == '\'' && !ppcs->state.in_string)
        {
            ppcs->state.in_char = !ppcs->state.in_char;
        }
    }

    return GM_TRUE;
}




gm_bool_t logical_line_reset(logical_line_t *lp)
{
    GM_PARAM_CHECK(GM_NULL == lp, GM_FALSE);

    GM_MEMSET((gm_void_t*)lp->buff, 0, lp->size+1);

    lp->pos = 0;
    lp->size = 0;

}

gm_bool_t line_state_reset(line_state_t *state)
{
    GM_PARAM_CHECK(GM_NULL == state, GM_FALSE);

    GM_MEMSET((gm_void_t*)state, 0, sizeof(line_state_t));

    return GM_TRUE;
}


gm_bool_t ppcs_get_next_line(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    // 读完了
    if(ppcs->frb_read->reach_eof)
    {
        return GM_TRUE;
    }

    gm_char_t ch = 0;
    gm_bool_t line_complete = GM_FALSE;
    gm_size_t line_buf_pos = 0;

    logical_line_reset(ppcs->lp);
    line_state_reset(&ppcs->state);

    // 自动更新起始行号
    ppcs->lp->line_start = ppcs->lp->line_end + 1;

    for( ; !line_complete; )
    {
        ch = get_next_char(ppcs->frb_read);

        if(ch == EOF)
        {
            if (line_buf_pos == 0)
            {
                // if (line_no) *line_no = 0;
                return GM_TRUE;  // 文件结束，没有数据
            }
            break;  // 文件结束，但还有数据
        }
        
        // 处理续行符
        if(handle_line_continuation(ppcs, ch))
        {
            continue;
        }

        // 处理注释
        gm_char_t output_ch = ch;
        gm_bool_t is_comment = handle_comment(ppcs, ch, &output_ch);
        if(is_comment)
        {
            continue;
        }

        if(ch == '\r')
        {
            continue;       // '\r'不存储，避免多了一行
        }

        // 记录行号
        if(ch == '\n')
        {
            ppcs->lp->line_end++;

            if(ppcs->state.in_continuation)
            {
                ppcs->state.in_continuation = GM_FALSE;
                continue;  // 续行状态，跳过这个换行
            }
            else
            {
                line_complete = GM_TRUE;
            }
        }

        // 如果不是注释，更新字符串/字符状态
        update_context_state(ppcs, ch);

        // 存储字符到行缓冲区，换行符不存储，统一在结束时加上
        if (line_buf_pos < ppcs->lp->capacity - 1)
        {
            if(output_ch != '\n')
            {
                ppcs->lp->buff[line_buf_pos++] = output_ch;
            }
        }
        else
        {
            // 行缓冲区不足，动态扩展
            if(logical_line_buff_realloc(ppcs->lp))
            {
                ppcs->lp->buff[line_buf_pos++] = output_ch;
            }
            else
            {
                GM_DEBUG(PPCS_TAG, "logical_line_buff_realloc fail\n");
                return GM_FALSE;
            }
        }

        // 如果行已完成，检查是否需要提前结束
        if (line_complete && !ppcs->state.in_continuation)
        {
            break;
        }
    }

    // 去除尾部空白
    for(; line_buf_pos &&
        ppcs->lp->buff[line_buf_pos - 1] == ' ';)
    {
        ppcs->lp->buff[--line_buf_pos] = '\0';
    }

    // 确保行缓冲区以换行符结尾
    // ppcs->lp->buff[line_buf_pos] = '\n';
    ppcs->lp->buff[line_buf_pos] = 0;
    ppcs->lp->size = line_buf_pos;

    return GM_TRUE;
}





GM_LOCAL gm_bool_t ppcs_handle_current_line(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);


    if (ppcs->lp->size == 0)
    {
        ppcs_write_newlines(ppcs->fb_write,
            ppcs->lp->line_end - ppcs->lp->line_start + 1);
        return GM_TRUE;
    }

    // 跳过多余的空格
    ppcs_skip_redundant_space(ppcs->lp);
    // gm_size_t pos = ppcs->lp->pos;

    // // 可以把多余的空格写回源文件
    // if(ppcs->lp->pos > 0 && cond_compile_is_acitve(ppcs->cond))
    // {
    //     ppcs_write_string_result(ppcs->fb_write, ppcs->lp->buff, ppcs->lp->pos);
    // }



    // 处理预处理指令
    if(ppcs_is_direct_prefix(ppcs->lp->buff[ppcs->lp->pos]))
    {
        ppcs->lp->pos++;
        gm_bool_t status = handle_directive(ppcs);
        if(GM_FALSE == status)
        {
            GM_DEBUG(PPCS_TAG, "handle_directive fail\n");
            return GM_FALSE;
        }
    }
    else if(cond_compile_is_acitve(ppcs->cond))
    {
        // 活跃分支中的代码需要进行宏展开
        handle_expand_macro(ppcs);
    }

    // 为保证行号统一，每行都需要写入换行符
    ppcs_write_newlines(ppcs->fb_write,
        ppcs->lp->line_end - ppcs->lp->line_start + 1);

    return GM_TRUE;
}


GM_LOCAL gm_bool_t ppcs_parse(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);
    gm_bool_t status = GM_FALSE;

    gm_char_t tmp = 0;
    gm_char_t *buff = GM_NULL;

    file_read_buff_open(ppcs->frb_read);
    gm_file_buffer_open(ppcs->fb_write);

    for( ; 1 ; )
    {
        // 获取当前行
        status = ppcs_get_next_line(ppcs);
        if(GM_FALSE == status)
        {
            GM_DEBUG(PPCS_TAG, "ppcs_get_next_line fail\n");
            break;
        }

        // buff = ppcs->lp->buff;
        // gm_size_t len = GM_STRLEN(buff);
        // ppcs_write_string_result(ppcs->fb_write, buff, GM_STRLEN(buff));
        // char *temp = "\n";
        // for(gm_index_t i = ppcs->lp->line_start; i < ppcs->lp->line_end; i++)
        // {
        //     ppcs_write_string_result(ppcs->fb_write, temp, GM_STRLEN(temp));
        // }



        // 处理当前行
        status = ppcs_handle_current_line(ppcs);
        if(GM_FALSE == status)
        {
            GM_DEBUG(PPCS_TAG, "ppcs_handle_current_line fail\n");
            return GM_FALSE;
        }

        if (ppcs->frb_read->reach_eof)
        {
            break;
        }
    }

    return status;
}



// 预处理开始
GM_PUBLIC gm_bool_t ppcs_start(gm_void_t)
{
    GM_PARAM_CHECK(GM_NULL == g_ppcs_context, GM_FALSE);

    GM_DEBUG(PPCS_TAG, "start\n");

    gm_bool_t status = GM_FALSE;
    status = ppcs_parse(g_ppcs_context);
    if(GM_FALSE == status)
    {
        GM_DEBUG(PPCS_TAG, "ppcs_parse fail\n");
        return GM_FALSE;
    }

    GM_DEBUG(PPCS_TAG, "finish!\n");

    return GM_TRUE;
}


// 预处理上下文初始化
GM_PUBLIC ppcs_context_t* ppcs_init(gm_char_t *input_name,
    gm_char_t *output_name, gm_size_t size)
{
    GM_PARAM_CHECK(GM_NULL == input_name, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == output_name, GM_NULL);

    gm_bool_t is_error = GM_FALSE;

    if(g_ppcs_context)
    {
        return g_ppcs_context;
    }

    do
    {
        g_ppcs_context = (ppcs_context_t*)GM_MALLOC(sizeof(ppcs_context_t));
        if(GM_NULL == g_ppcs_context)
        {
            GM_DEBUG(PPCS_TAG, "g_ppcs_context GM_MALLOC fail\n");
            is_error = GM_TRUE;
            break;
        }

        GM_MEMSET((gm_void_t*)g_ppcs_context, 0, sizeof(ppcs_context_t));
    
        g_ppcs_context->input_name = input_name;
        g_ppcs_context->frb_read = file_read_buff_create(input_name, FILE_BUFF_SIZE);
        if(GM_NULL == g_ppcs_context->frb_read)
        {
            GM_DEBUG(PPCS_TAG, "file_read_buff_create fail\n");
            is_error = GM_TRUE;
            break;
        }

        g_ppcs_context->lp = logical_line_create(FILE_BUFF_SIZE);
        if(GM_NULL == g_ppcs_context->lp)
        {
            GM_DEBUG(PPCS_TAG, "logical_line_create fail\n");
            is_error = GM_TRUE;
            break;
        }
    
        g_ppcs_context->output_name = output_name;
        g_ppcs_context->fb_write = gm_file_buffer_create(output_name, FILE_WRITE_ONLY, FILE_BUFF_SIZE);
        if(GM_NULL == g_ppcs_context->fb_write)
        {
            GM_DEBUG(PPCS_TAG, "gm_file_buffer_create fail\n");
            is_error = GM_TRUE;
            break;
        }

        g_ppcs_context->macro_table = macro_table_create();
        if(GM_NULL == g_ppcs_context->macro_table)
        {
            GM_DEBUG(PPCS_TAG, "macro_table_create fail\n");
            is_error = GM_TRUE;
            break;
        }

        g_ppcs_context->cond = cond_compile_create(FILE_BUFF_SIZE);
        if(GM_NULL == g_ppcs_context->cond)
        {
            GM_DEBUG(PPCS_TAG, "cond_compile_create fail\n");
            is_error = GM_TRUE;
            break;
        }

        g_ppcs_context->ppcs_pool = gm_region_create(REGION_SIZE);
        if(GM_NULL == g_ppcs_context->ppcs_pool)
        {
            GM_DEBUG(PPCS_TAG, "gm_region_create fail\n");
            is_error = GM_TRUE;
            break;
        }
    }while(0);

    if(is_error)
    {
        ppcs_destroy(g_ppcs_context);
    }

    return g_ppcs_context;
}

// 预处理上下文销毁
GM_PUBLIC gm_bool_t ppcs_destroy(ppcs_context_t *ppcs)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    if(ppcs->lp) logical_line_destroy(ppcs->lp);
    if(ppcs->frb_read) file_read_buff_destroy(ppcs->frb_read);
    if(ppcs->fb_write) gm_file_buffer_destroy(ppcs->fb_write);
    if(ppcs->macro_table) macro_table_destroy(ppcs->macro_table);
    if(ppcs->cond) cond_compile_destroy(ppcs->cond);
    if(ppcs->ppcs_pool) gm_region_destroy(ppcs->ppcs_pool);
    GM_FREE(ppcs);
    ppcs = GM_NULL;

    return GM_TRUE;
}

