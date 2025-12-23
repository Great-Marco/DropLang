

#include "directive.h"
// 对预处理指令集进行处理

GM_LOCAL gm_bool_t handle_directive_define(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_undef(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_if(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_elif(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_else(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_ifdef(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_ifndef(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_endif(line_handler_t *handler,
    logic_line_t *line);
GM_LOCAL gm_bool_t handle_directive_include(line_handler_t *handler,
    logic_line_t *line);


GM_LOCAL dir_keyword_t g_dir_keyword[DIR_MAX] = 
{
    {DIR_DEFINE, "define",  handle_directive_define},
    {DIR_UNDEF, "undef",    handle_directive_undef},
    {DIR_IF,    "if",       handle_directive_if},
    {DIR_ELIF, "elif",      handle_directive_elif},
    {DIR_ELSE, "else",      handle_directive_else},
    {DIR_IFDEF, "ifdef",    handle_directive_ifdef},
    {DIR_IFNDEF, "ifndef",  handle_directive_ifndef},
    {DIR_ENDIF, "endif",    handle_directive_endif},
    {DIR_INCLUDE, "include", handle_directive_include},
};

GM_LOCAL gm_bool_t skip_redundant_space(logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line->buff, GM_FALSE);

    // 跳过多余的空白
    for(; line->pos < line->size &&
        line->buff[line->pos] == ' ';
        line->pos++);

    return GM_TRUE;
}

GM_LOCAL gm_bool_t handle_directive_by_name(line_handler_t *handler,
    logic_line_t *line, gm_char_t *str, gm_size_t len)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == str, GM_FALSE);

    // 优化处理：长度超过目前所有预处理关键字，说明语法错误
    if(len > 7)
    {
        GM_DEBUG(DIR_TAG, "expect a directive\n");
        return GM_FALSE;
    }

    for(gm_size_t i = 0; i < DIR_MAX; i++)
    {
        if(0 == GM_STRNCMP(str, g_dir_keyword[i].keyword, len))
        {
            // 跳过多余的空格
            line->pos += len;
            skip_redundant_space(line);

            // 找到匹配的关键字, 并执行对应的处理函数
            handle_func_t func = g_dir_keyword[i].func;
            if(!func)
            {
                return GM_FALSE;
            }

            return (*func)(handler, line);
        }
    }

    // 没有找到匹配的关键字
    GM_DEBUG(DIR_TAG, "expect a directive\n");
    return GM_FALSE;
}

GM_PUBLIC cond_compile_node_t* cond_compile_get_top(cond_compile_t *cc)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == cc, GM_NULL);

    return cc->top;
}


GM_PUBLIC gm_bool_t cond_compile_top_isempty(cond_compile_t *cc)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    return cc->depth == 0;
}

GM_PUBLIC gm_bool_t cond_compile_current_is_active(cond_compile_t *cc)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == cc, GM_TRUE);

    if(GM_NULL ==  cc->top || 0 == cc->depth)
    {
        return GM_TRUE;
    }

    for(cond_compile_node_t *n = cc->top; n; n = n->prev)
    {
        // 任何一层不活跃，整个块就不活跃，综合嵌套层考虑
        if(GM_FALSE == n->is_active)
        {
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}


GM_LOCAL gm_bool_t cond_compile_push_node(gm_region_t *pool,
    cond_compile_t *cc, COND_COMPILE_E type, gm_size_t line, 
    gm_bool_t is_active, gm_bool_t seen_true, gm_bool_t in_else_branch)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == pool, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    cond_compile_node_t *node = GM_NULL;
    node = (cond_compile_node_t*)gm_region_alloc(pool, sizeof(cond_compile_node_t));
    if(GM_NULL == node)
    {
        GM_DEBUG(DIR_TAG, "node gm_region_alloc fail\n");
        return GM_FALSE;
    }

    node->type = type;
    node->line = line;
    node->is_active = is_active;
    node->seen_true = seen_true;
    node->in_else_branch = in_else_branch;


    // 压栈
    node->prev = cc->top;
    cc->top = node;
    cc->depth++;

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t cond_compile_pop_node(cond_compile_t *cc)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    if(cc->depth)
    {
        cc->top = cc->top->prev;
        cc->depth--;
    }

    return GM_TRUE;
}


GM_PUBLIC gm_bool_t cond_compile_is_acitve(cond_compile_t *cc)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == cc, GM_TRUE);

    if(GM_NULL == cc->top && 0 == cc->depth)
    {
        return GM_TRUE;
    }

    for(cond_compile_node_t *n = cc->top; n; n = n->prev)
    {
        if(GM_FALSE == n->is_active)
        {
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}

GM_LOCAL gm_bool_t cond_compile_init(cond_compile_t *cc)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    cc->depth = 0;
    cc->top = GM_NULL;

    return GM_TRUE;
}

GM_LOCAL gm_bool_t cond_compile_deinit(cond_compile_t *cc)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == cc, GM_FALSE);

    cc->depth = 0;
    cc->top = GM_NULL;

    return GM_TRUE;
}

logic_line_t* logical_line_create(gm_size_t capacity)
{
    logic_line_t *line = GM_NULL;
    line = (logic_line_t*)GM_MALLOC(sizeof(logic_line_t));
    if(GM_NULL == line)
    {
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)line, 0, sizeof(logic_line_t));

    line->buff = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * capacity);
    if(GM_NULL == line->buff)
    {
        GM_DEBUG(DIR_TAG, "line->buff GM_MALLOC fail\n");
        GM_FREE(line);
        return GM_NULL;
    }

    line->capacity = capacity;

    return line;
}

gm_bool_t logical_line_destroy(logic_line_t *line)
{
    GM_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    GM_FREE(line->buff);
    GM_FREE(line);

    return GM_TRUE;
}

gm_bool_t logical_line_buff_realloc(logic_line_t *line)
{
    GM_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_char_t *buff = GM_NULL;
    line->capacity *= 2;
    buff = (gm_char_t*)GM_REALLOC(line->buff, line->capacity);
    if(GM_NULL == buff)
    {
        GM_DEBUG(DIR_TAG, "buff GM_REALLOC fail\n");
        return GM_FALSE;
    }

    line->buff = buff;
    return GM_TRUE;
}


GM_PUBLIC line_handler_t* line_handler_create(gm_size_t pool_size)
{
    gm_bool_t is_ok = GM_FALSE;
    line_handler_t *handler = GM_NULL;

    do
    {
        handler = (line_handler_t*)GM_MALLOC(sizeof(line_handler_t));
        if(!handler)
        {
            GM_DEBUG(DIR_TAG, "handler GM_MALLOC fail\n");
            break;
        }


        handler->pool = gm_region_create(pool_size);
        if(!handler->pool)
        {
            GM_DEBUG(DIR_TAG, "handler->pool gm_region_create fail\n");
            is_ok = GM_FALSE;
            break;
        }

        is_ok = macro_table_init(&handler->macro_table);
        if(!is_ok)
        {
            GM_DEBUG(DIR_TAG, "handler->macro_table macro_table_init fail\n");
            break;
        }

        is_ok = cond_compile_init(&handler->cc);
        if(!is_ok)
        {
            GM_DEBUG(DIR_TAG, "handler->cc cond_compile_init fail\n");
            break;
        }

        is_ok = GM_TRUE;
    }while(0);
    
    if(!is_ok)
    {
        line_handler_destroy(handler);
        return GM_NULL;
    }

    return handler;
}



GM_PUBLIC gm_bool_t line_handler_destroy(line_handler_t* handler)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == handler, GM_FALSE);

    if(handler->pool)
    {
        gm_region_destroy(handler->pool);
    }

    macro_table_deinit(&handler->macro_table);
    cond_compile_deinit(&handler->cc);

    GM_FREE(handler);

    return GM_TRUE;
}




GM_LOCAL gm_void_t* line_handler_alloc(line_handler_t *handler, gm_size_t size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_NULL);

    return gm_region_alloc(handler->pool, size);
}

GM_LOCAL gm_char_t* line_handler_strdup(line_handler_t *handler,
    gm_char_t *src, gm_size_t len)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_NULL);
    GM_LOCAL_PARAM_CHECK(GM_NULL == src, GM_NULL);

    gm_char_t *dst = GM_NULL;
    dst = (gm_char_t*)line_handler_alloc(handler, sizeof(gm_char_t)*(len + 1));
    GM_MEMCPY((gm_void_t*)dst, src, len);
    dst[len] = 0;

    return dst;
}



GM_LOCAL gm_bool_t write_string_result(gm_file_buffer_t *fb,
    gm_char_t *buff, gm_int32_t len)
{
    return gm_file_buffer_write_string(fb, buff, len);
}


// 写入n个换行符
GM_LOCAL gm_bool_t write_newlines(gm_file_buffer_t *fb, gm_size_t n)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    for(gm_size_t i = 0; i < n; i++)
    {
        write_string_result(fb, "\n", 1);
    }

    return GM_TRUE;
}






// 识别一个标识符，返回长度
GM_LOCAL gm_size_t handle_Identify(gm_char_t *buff, gm_size_t size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, 0);


    // 识别出标识符前缀
    if(GM_FALSE == check_is_identify_prefix(buff[0]))
    {
        return 0;
    }

    // 检查后续字符
    for(gm_size_t len = 1; len < size; len++)
    {
        // 找到第一个非标识符语法的字符
        if(!(check_is_identify_prefix(buff[len])
            || check_is_num_prefix(buff[len])))
        {
            return len;
        }
    }

    // 没有找到，说明剩余字符都符合标识符语法
    return size;
}

// 简单处理，只能识别整型常量
GM_LOCAL gm_bool_t handle_const_expr(gm_char_t *buff, gm_size_t size, gm_bool_t *value)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == value, GM_FALSE);


    // 最高位是数字0，整型常量语法错误
    if(buff[0] == '0' && size > 1)
    {
        return GM_FALSE;
    }

    for(gm_size_t i = 0; i < size; i++)
    {
        // 中间存在非数字字符就是语法错误了
        if(GM_FALSE == check_is_num_prefix(buff[i]))
        {
            return GM_FALSE;
        }
    }

    // 数字合法，只需要判断最高位是否为0
    *value = (buff[0] != '0');

    return GM_TRUE;
}


GM_LOCAL gm_bool_t handle_identify_expr(macro_t *macro, gm_char_t *buff,
    gm_size_t size, gm_bool_t *value)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == macro, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == value, GM_FALSE);

    // 识别出标识符
    if(GM_FALSE == check_is_identify_prefix(buff[0]))
    {
        return GM_FALSE;    // 语法错误
    }

    gm_size_t len = handle_Identify(buff, size);

    // 从宏表中查看该标识符是否定义

    macro_node_t *node = GM_NULL;
    gm_char_t tmp = buff[len];
    buff[len] = 0;
    *value = get_macro_value(macro, buff, &node);

    buff[len] = tmp;    // 恢复原值

    return GM_TRUE;
}



// 处理嵌套宏展开
GM_LOCAL gm_bool_t handle_expand_nested_macro(
    gm_file_buffer_t *fb_write, gm_char_t *buff, gm_size_t len)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_write, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, GM_FALSE);

    // TODO: 这里先直接展开，不处理嵌套宏，实际上需要把展开的宏
    // 逆序压栈，然后取栈顶，查宏表，为空，就写入目标文件，不为空就继续
    // 展开，逆序压栈，取顶，查宏表，循环直到栈为空。宏展开时需要区分token
    write_string_result(fb_write, buff, len);

    return GM_TRUE;
}


GM_LOCAL gm_bool_t handle_expand_macro(line_handler_t *handler,
    logic_line_t *line, gm_file_buffer_t *fb_write)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    // 遍历当前行，然后不断识别出一个个标识符，对标识符进行查宏表，进行替换
    // 注意字符串双引号中的标识符不需要进行宏替换

    gm_size_t len = 0;
    gm_size_t start = 0;
    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;
    macro_node_t *macro = GM_NULL;

    gm_bool_t in_char = GM_FALSE;
    gm_bool_t in_string = GM_FALSE;
    gm_bool_t is_get = GM_FALSE;
    gm_char_t tmp = 0;


    // 可以把多余的空格写回源文件
    if(pos > 0 && cond_compile_is_acitve(&handler->cc))
    {
        write_string_result(fb_write, buff, pos);
    }

    // 遍历逻辑行后面的字符
    for(gm_char_t ch = 0; pos < size; pos++)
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
                // 结束字符串，长度为pos-start+1;包含双引号
                write_string_result(fb_write, buff+start, pos-start+1);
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
                // 结束字符串，长度为pos-start+1;包含单引号
                write_string_result(fb_write, buff+start, pos-start+1);
            }
            continue;
        }

        // 字符串和字符常量不进行宏展开
        if(in_string || in_char)
        {
            continue;
        }

        // 识别标识符
        if(check_is_identify_prefix(ch))
        {
            len = handle_Identify(buff+pos, size-pos);
            // 暂存一个字符作为结束符
            tmp = buff[pos+len];
            buff[pos+len] = 0;
            is_get = get_macro_value(
                &handler->macro_table, buff+pos, &macro);
            if(is_get)
            {
                // 查找到宏，需要替换，注意嵌套宏展开
                handle_expand_nested_macro(fb_write,
                    macro->value, macro->value_len);
            }
            else
            {
                // 不是宏，而是常规标识符，直接写
                write_string_result(fb_write, buff+pos, len);
            }

            buff[pos+len] = tmp; // 还原后面的字符
            pos += len-1;
        }
        else
        {
            // 不属于标识符，跳过宏展开，直接写入
            write_string_result(fb_write, buff+pos, 1);
        }
    }

    return GM_TRUE;
}


GM_LOCAL gm_bool_t handle_directive_include(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    // 待扩展，先空实现

    return GM_TRUE;
}


// 处理宏定义
GM_LOCAL gm_bool_t handle_directive_define(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;

    if(!cond_compile_is_acitve(&handler->cc))
    {
        return GM_TRUE;
    }

    // 识别出第一个标识符宏名称，识别不到就是语法错误
    gm_size_t len = handle_Identify(buff+pos, size - pos);
    if(0 == len)
    {
        GM_DEBUG(DIR_TAG, "handle_Identify fail\n");
        return GM_FALSE;
    }

    // 复制该字符串
    gm_char_t *ident = line_handler_strdup(handler, buff+pos, len);

    // 查找宏表中的值，能够查到就是重定义了
    macro_node_t *macro = GM_NULL;
    gm_bool_t is_get = get_macro_value(&handler->macro_table, ident, &macro);
    if(is_get)
    {
        // 宏重定义
        GM_DEBUG(DIR_TAG, "macro %s is define at line %d\n", ident, macro->line);
        return GM_FALSE;
    }

    // 继续查看后面剩余字符是否有内容，有就需要添加到宏表中
    pos += len;
    
    // 先跳过多余的空格
    line->pos = pos;
    skip_redundant_space(line);
    pos = line->pos;

    gm_char_t *value = GM_NULL;
    // 后面还有字符，直接复制
    if(pos < size)
    {
        // 宏定义的值有内容
        len = size - pos;
        value = line_handler_strdup(handler, buff+pos, len);
    }

    macro = (macro_node_t*)line_handler_alloc(handler, sizeof(macro_node_t));
    macro->line = line->start;
    macro->value = value;
    macro->value_len = len;

    add_macro(&handler->macro_table, ident, macro);

    return GM_TRUE;
}

// 解除宏定义
GM_LOCAL gm_bool_t handle_directive_undef(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;

    if (!cond_compile_is_acitve(&handler->cc))
    {
        return GM_TRUE;
    }

    // 识别出第一个标识符宏名称，识别不到就是语法错误
    gm_size_t len = handle_Identify(buff+pos, size - pos);
    if(0 == len)
    {
        GM_DEBUG(DIR_TAG, "handle_Identify fail\n");
        return GM_FALSE;
    }

    if(pos+len != size)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] expect only one identify", line->start);
        return GM_FALSE;
    }

    gm_char_t temp = buff[pos+len];
    buff[pos+len] = 0;
    remove_macro(&handler->macro_table, buff+pos);
    buff[pos+len] = temp;

    return GM_TRUE;
}


GM_LOCAL gm_bool_t handle_directive_ifdef(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;
    gm_bool_t value = GM_FALSE;
    gm_bool_t status = GM_FALSE;

    status = handle_identify_expr(&handler->macro_table,
        buff + pos, size-pos, &value);
    if(!status)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] expect a identify\n",
            line->start);
        return GM_FALSE;
    }

    // 当前块活跃且表达式为真，后面代码块才为真
    status = cond_compile_current_is_active(&handler->cc);
    gm_bool_t is_active = status && value;
    status = cond_compile_push_node(handler->pool, &handler->cc,
        COND_IFDEF, line->start, is_active, value, GM_FALSE);
    if(!status)
    {
        GM_DEBUG(DIR_TAG, "cond_compile_push_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}


GM_LOCAL gm_bool_t handle_directive_ifndef(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;
    gm_bool_t value = GM_FALSE;
    gm_bool_t status = GM_FALSE;

    status = handle_identify_expr(&handler->macro_table,
        buff+pos, size-pos, &value);
    if(GM_FALSE == status)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] expect a identify\n",
            line->start);
        return GM_FALSE;
    }

    // 当前块活跃且表达式为假，后面代码块才为真
    status = cond_compile_current_is_active(&handler->cc);
    gm_bool_t is_active = status && (!value);
    status = cond_compile_push_node(handler->pool, &handler->cc,
        COND_IFDEF, line->start, is_active, !value, GM_FALSE);
    if(GM_FALSE == status)
    {
        GM_DEBUG(DIR_TAG, "cond_compile_push_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}

GM_LOCAL gm_bool_t handle_directive_if(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;
    gm_bool_t status = GM_FALSE;
    gm_bool_t value = GM_FALSE;

    // if 后面表达式支持常量和宏是否定义
    if(check_is_identify_prefix(buff[pos]))
    {
        status = handle_identify_expr(&handler->macro_table,
            buff + pos, size-pos, &value);
    }
    else
    {
        // 非标识符前缀的，按照常量表达式计算
        status = handle_const_expr(buff+pos, size-pos, &value);
    }
    if(GM_FALSE == status)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] expect a expression\n",
            line->start);
        return GM_FALSE;
    }
    
    // 当前块活跃且表达式为真，后面代码块才为真
    status = cond_compile_current_is_active(&handler->cc);
    gm_bool_t is_active = status && value;
    status = cond_compile_push_node(handler->pool, &handler->cc,
        COND_IF, line->start, is_active, value, GM_FALSE);
    if(GM_FALSE == status)
    {
        GM_DEBUG(DIR_TAG, "cond_compile_push_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}

GM_LOCAL gm_bool_t handle_directive_elif(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    cond_compile_node_t *top = cond_compile_get_top(&handler->cc);
    if(GM_NULL == top)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] no match #if\n", line->start);
        return GM_FALSE;
    }

    if (top->type != COND_IF && top->type != COND_IFDEF &&
        top->type != COND_IFNDEF && top->type != COND_ELIF)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] #elif is invalid\n", line->start);
        return GM_FALSE;
    }

    if(top->in_else_branch)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] #elif is not allow after #else at line[%d]\n",
            line->start, top->line);
        return GM_FALSE;
    }

    // 如果已经有活跃块，则该#elif块不活跃
    top->type = COND_ELIF;
    top->line = line->start;
    if(top->seen_true)
    {
        top->is_active = GM_FALSE;
        return GM_TRUE;
    }

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;
    gm_bool_t value = GM_FALSE;
    gm_bool_t status = GM_FALSE;
    // elif 后面表达式支持常量和宏是否定义
    if(check_is_identify_prefix(buff[pos]))
    {
        status = handle_identify_expr(&handler->macro_table,
            buff + pos, size-pos, &value);
    }
    else
    {
        // 非标识符前缀的，按照常量表达式计算
        status = handle_const_expr(buff+pos, size-pos, &value);
    }

    if(GM_FALSE == status)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] expect a expression\n",
            line->start);
        return GM_FALSE;
    }

    // 判断当前代码块分支是否活跃
    status = cond_compile_current_is_active(&handler->cc);
    top->is_active = !status && value;
    top->seen_true = value;

    return GM_TRUE;
}

GM_LOCAL gm_bool_t handle_directive_else(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    cond_compile_node_t *top = cond_compile_get_top(&handler->cc);
    if(GM_NULL == top)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] no match #if\n", line->start);
        return GM_FALSE;
    }

    if (top->type != COND_IF && top->type != COND_IFDEF &&
        top->type != COND_IFNDEF && top->type != COND_ELIF)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] #else is invalid\n", line->start);
        return GM_FALSE;
    }

    if(top->in_else_branch)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] #else is repeat at line[%d]\n",
            line->start, top->line);
        return GM_FALSE;
    }

    // 如果已经有活跃块，则该#else块不活跃
    top->type = COND_ELSE;
    top->in_else_branch = GM_TRUE;
    top->line = line->start;
    if(top->seen_true)
    {
        top->is_active = GM_FALSE;
        return GM_TRUE;
    }

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;

    // 最后一个不是换行符，说明语法错误
    if(pos != size)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] expect a #else expr\n",
            line->start);
        return GM_FALSE;
    }
    
    gm_bool_t is_active = cond_compile_current_is_active(&handler->cc);
    top->is_active = !is_active;
    top->seen_true = GM_TRUE;

    return GM_TRUE;
}

GM_PUBLIC gm_bool_t handle_directive_endif(line_handler_t *handler,
    logic_line_t *line)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == line, GM_FALSE);

    cond_compile_node_t *top = cond_compile_get_top(&handler->cc);
    if(GM_NULL == top)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] #endif is invalid\n",
            line->start);
        return GM_FALSE;
    }

    gm_size_t pos = line->pos;
    gm_size_t size = line->size;
    gm_char_t *buff = line->buff;

    // 最后一个不是换行符，说明语法错误
    if(pos != size)
    {
        GM_DEBUG(DIR_TAG, "error: at line[%d] #endif is invalid",
            line->start);
        return GM_FALSE;
    }

    gm_bool_t status = cond_compile_pop_node(&handler->cc);
    if(GM_FALSE == status)
    {
        GM_DEBUG(DIR_TAG, "cond_compile_pop_node fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}


GM_LOCAL gm_bool_t handle_directive(line_handler_t *handler,
    logic_line_t *line)
{
    GM_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    gm_size_t len = 0;
    gm_size_t pos = line->pos;
    gm_char_t *buff = line->buff;
    gm_size_t size = line->size;

    // 跳过多余的空白
    skip_redundant_space(line);
    pos = line->pos;

    // 识别出一个标识符token
    if(GM_FALSE == check_is_identify_prefix(buff[pos]))
    {
        // 语法错误，不是预处理指令
        GM_DEBUG(DIR_TAG, "expect a directive\n");
        return GM_FALSE;
    }
    else
    {
        len = handle_Identify(buff+pos, size - pos);
    }

    // 执行对应类型的指令
    gm_bool_t is_success = handle_directive_by_name(
        handler, line, buff+pos, len);
    if(!is_success)
    {
        GM_DEBUG(DIR_TAG, "handle_directive_by_name fail\n");
    }

    return is_success;
}



GM_PUBLIC gm_bool_t line_handler_run(line_handler_t *handler,
    logic_line_t *line, gm_file_buffer_t *fb_write)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == handler, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == line, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb_write, GM_FALSE);

    // 空行直接写换行符
    if(line->size == 0)
    {
        write_newlines(fb_write, line->end - line->start + 1);
        return GM_TRUE;
    }

    // 跳过多余的空格
    skip_redundant_space(line);
    // gm_size_t pos = line->pos;

    // // 可以把多余的空格写回源文件
    // if(line->pos > 0 && cond_compile_is_acitve(&handler->cc))
    // {
    //     write_string_result(ppcs->fb_write, line->buff, line->pos);
    // }

    // 处理预处理指令
    if(check_is_direct_prefix(line->buff[line->pos]))
    {
        line->pos++;
        gm_bool_t is_success = handle_directive(handler, line);
        if(!is_success)
        {
            GM_DEBUG(DIR_TAG, "handle_directive fail\n");
            return GM_FALSE;
        }
    }
    else if(cond_compile_is_acitve(&handler->cc))
    {
        // 活跃分支中的代码需要进行宏展开
        handle_expand_macro(handler, line, fb_write);
    }

    // 为保证行号统一，每行都需要写入换行符
    write_newlines(fb_write, line->end - line->start + 1);

    return GM_TRUE;
}
