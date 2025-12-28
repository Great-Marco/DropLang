/**********************************************************
 * 文件名称: lexer.c
 * 文件功能: 词法分析的具体实现
 * 
 * 【实现概述】
 * 1. 使用文件缓冲区读取预处理后的文件，进行词法分析
 * 2. 使用流式方式产生token，一次产生一定的token，由语法分析驱动
 * 
 * 【核心算法】
 * 1. 看注释
 * 
 * 【性能考虑】
 * 1. token节点的分配采用内存池
 * 2. 字符串的存储采用字符串驻留表
 * 3. 采用流式识别的方式创建token，先产生一定的token，用完继续产生
 * 4. 源文件的读取采用文件缓冲区
 * 5. 具体的词法分析考虑采用表驱动的方式优化
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/

#include "lexer.h"

GM_LOCAL token_stream_t g_token_stream = {0};
GM_LOCAL lexer_file_t *g_lexer_file = GM_NULL;
GM_LOCAL gm_size_t g_line = 1;
GM_LOCAL gm_size_t g_column = 1;

// 关键字
GM_LOCAL gm_char_t *keyword[] = 
{
    // "main",
    "return",
    "if",
    "else",

    "for",
    "while",
    "break",

    "int",
    "char",
    "double",

};

// 产生一个token
GM_LOCAL gm_bool_t lexer(lexer_file_t *lf);

// 获取源码字符
GM_LOCAL gm_size_t read_source(lexer_file_t *lf, gm_char_t *buff,
    gm_size_t size, gm_size_t offset)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, 0);
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, 0);

    if(!lf->is_open)
    {
        return 0;
    }

    GM_DEBUG(LEXER_TAG, "size = %d, offset = %d\n", size, offset);

    // 偏移 offset
    gm_bool_t ret = fseek(lf->fp, offset, SEEK_SET);
    if(ret)
    {
        GM_DEBUG(LEXER_TAG, "fseek fail, offset = %d\n", offset);
        return 0;
    }

    // 先清空 buff
    GM_MEMSET((void*)buff, 0, size);

    // 读取 size 个字节到buff，预处理已经解决中文半字问题，全部都是单个字符
    gm_size_t read_bytes = fread((void*)buff,
        sizeof(gm_char_t), size , lf->fp);

    if(read_bytes < size)
    {
        if(feof(lf->fp))
        {
            GM_DEBUG(LEXER_TAG, "%s read_bytes = %d, has read end\n",
                lf->file_name, read_bytes);
            buff[read_bytes] = 0;
        }
        if(ferror(lf->fp))
        {
            GM_DEBUG(LEXER_TAG, "%s fread error\n", lf->file_name);
            read_bytes = 0;
        }
    }
    else
    {
        GM_DEBUG(LEXER_TAG, "%s read_bytes = %d\n", lf->file_name, read_bytes);
    }

    GM_PRINTF("%s\n", buff);
    GM_DEBUG(LEXER_TAG, "buff_len = %d\n", strlen(buff));

    return read_bytes;

}

// 创建一个 lexer_buff_t
GM_LOCAL lexer_buff_t* lexer_buff_create(gm_size_t buff_size)
{
    lexer_buff_t *lb = (lexer_buff_t*)GM_MALLOC(sizeof(lexer_buff_t));
    if(!lb)
    {
        GM_DEBUG(LEXER_TAG, "lf GM_MALLOC fail\n");
        return GM_NULL;
    }

    lb->buff = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t)*(buff_size+1));
    if(!lb->buff)
    {
        GM_DEBUG(LEXER_TAG, "lf->buff GM_MALLOC fail\n");
        GM_FREE(lb);
        return GM_NULL;
    }
    GM_MEMSET(lb->buff, 0, buff_size+1);

    lb->pos = 0;
    lb->used = 0;
    lb->capacity = buff_size;

    return lb;
}

// 销毁一个 lexer_buff_t
GM_LOCAL gm_bool_t lexer_buff_destroy(lexer_buff_t *lb)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lb, GM_FALSE);

    GM_FREE(lb->buff);
    GM_FREE(lb);

    return GM_TRUE;
}

// 创建一个 lexer_file_t
GM_LOCAL lexer_file_t* lexer_file_create(const gm_char_t *file_name,
    gm_size_t len, gm_size_t buff_size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == file_name, GM_NULL);

    lexer_file_t *lf = (lexer_file_t*)GM_MALLOC(sizeof(lexer_file_t));
    if(!lf)
    {
        GM_DEBUG(LEXER_TAG, "lf GM_MALLOC fail\n");
        return GM_NULL;
    }

    lf->handle = lexer_buff_create(buff_size);
    if(!lf->handle)
    {
        GM_DEBUG(LEXER_TAG, "lf->handle GM_MALLOC fail\n");
        GM_FREE(lf);
        return GM_NULL;
    }

    lf->file_name = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t)*(len+1));
    if(!lf->file_name)
    {
        GM_DEBUG(LEXER_TAG, "lf->file_name GM_MALLOC fail\n");
        lexer_buff_destroy(lf->handle);
        GM_FREE(lf);
        return GM_NULL;
    }

    GM_MEMCPY(lf->file_name, file_name, sizeof(gm_char_t)*len);
    lf->file_name[len] = 0;

    lf->offset = 0;
    lf->fp = GM_NULL;
    lf->is_open = GM_FALSE;
    lf->reentry = GM_TRUE;
    lf->eof_reached = GM_FALSE;

    return lf;
}

// 打开文件
GM_LOCAL gm_bool_t lexer_file_open(lexer_file_t *lf)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, GM_FALSE);

    if(lf->is_open)
    {
        return GM_TRUE;
    }

    // 打开文件
    lf->fp = fopen(lf->file_name, "rb");
    if(!lf->fp)
    {
        GM_DEBUG(LEXER_TAG, "%s is not exist\n", lf->file_name);
        return GM_FALSE;
    }

    lf->is_open = GM_TRUE;

    return GM_TRUE;
}

// 关闭文件
GM_LOCAL gm_bool_t lexer_file_close(lexer_file_t *lf)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, GM_FALSE);

    if(!lf->is_open)
    {
        return GM_TRUE;
    }

    fclose(lf->fp);
    lf->is_open = GM_FALSE;

    return GM_TRUE;
}

// 销毁一个 lexer_buff_t
GM_LOCAL gm_bool_t lexer_file_destroy(lexer_file_t *lf)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, GM_FALSE);

    if(lf->handle) lexer_buff_destroy(lf->handle);
    lexer_file_close(lf);
    GM_FREE(lf->file_name);
    GM_FREE(lf);

    return GM_TRUE;
}

// 读取文件到缓冲区
GM_LOCAL gm_bool_t flush_lexer_buff(lexer_file_t *lf)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, 0);

    gm_char_t *read_buff = lf->handle->buff
        + lf->handle->used;
    gm_size_t need_read_bytes = lf->handle->capacity
        - lf->handle->used;

    if(!lf->eof_reached && need_read_bytes)
    {
        gm_size_t read_bytes = read_source(lf,
            read_buff, need_read_bytes, lf->offset);

        if(read_bytes < need_read_bytes)
        {
            lf->eof_reached = GM_TRUE;
        }

        // 计算偏移量
        lf->handle->pos = 0;
        lf->handle->used += read_bytes;
        lf->offset += read_bytes;
    }

    return GM_TRUE;
}

// 处理缓冲区最后的一个单词
GM_LOCAL gm_bool_t handle_lexer_buff_last_word(lexer_file_t *lf)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, TOKEN_ERROR);

    gm_bool_t status = TOKEN_UNFINISH;
    lexer_buff_t *p_handle = lf->handle;
    gm_size_t buff_remain = p_handle->used - p_handle->pos;

    if(!lf->eof_reached)
    {
        // 把未完成识别的字符串拷贝到 buff 开头
        if(buff_remain)
        {
            GM_MEMMOVE(p_handle->buff, p_handle->buff+ p_handle->pos, buff_remain);
        }

        // 重置 buff 标志
        p_handle->pos = 0;
        p_handle->used = buff_remain;
        lf->reentry = GM_TRUE;
    }
    else
    {
        if(buff_remain == 0)
        {
            // buff_remain == 0, 说明源文件分析完成了
            lf->reentry = GM_FALSE;
            // GM_DEBUG(LEXER_TAG, "source lexer success!\n");
        }
        else
        {
            // buff_remain > 0, 说明源文件中末尾有单词没有正确结束
            status = TOKEN_ERROR;
            lf->reentry = GM_FALSE;
            GM_DEBUG(LEXER_TAG, "source lexer fail!\n");
        }
    }

    return status;
}

// 初始化token流
GM_LOCAL gm_bool_t token_stream_init(token_stream_t *s)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == s, GM_FALSE);

    s->token_pool = gm_region_create(REGION_SIZE);
    if(!s->token_pool)
    {
        GM_DEBUG(LEXER_TAG, "gm_region_create fail\n");
        return GM_FALSE;
    }

    s->string_pool = gm_string_table_create();
    if(!s->string_pool)
    {
        GM_DEBUG(LEXER_TAG, "gm_string_table_create fail\n");
        gm_region_destroy(s->token_pool);
        return GM_FALSE;
    }

    s->token_head = GM_NULL;
    s->token_current = s->token_head;
    s->token_tail = s->token_head;
    s->token_count = 0;

    return GM_TRUE;
}

// 释放token流
GM_LOCAL gm_bool_t token_stream_free(token_stream_t *s)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == s, GM_FALSE);

    if(s->token_pool) gm_region_destroy(s->token_pool);
    if(s->string_pool) gm_string_table_destroy(s->string_pool);

    return GM_TRUE;
}

// 创建一个token
GM_LOCAL token_t* create_token(LEXER_TOKEN_E type, gm_char_t *text,
    gm_size_t text_len, gm_uint64_t data)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == text, GM_NULL);

    token_t *t = gm_region_alloc(g_token_stream.token_pool, sizeof(token_t));
    if(!t)
    {
        GM_DEBUG(LEXER_TAG, "t gm_region_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)t, 0, sizeof(token_t));
    t->line = g_line;
    t->column = g_column;

    t->type = type;
    t->text = text;
    t->text_len = text_len;
    t->data.all_data = data;

    return t;
}

// 产生n个token
GM_LOCAL gm_bool_t gen_tokens(gm_size_t n)
{
    if(!g_lexer_file->reentry && g_lexer_file->eof_reached)
    {
        return GM_FALSE;
    }

    gm_enum_t status = TOKEN_SUCCESS;
    for(gm_index_t i = 0; i < n && g_lexer_file->reentry; i++)
    {
        status = lexer(g_lexer_file);
        if(TOKEN_SUCCESS != status)
        {
            GM_DEBUG(LEXER_TAG, "status = %d\n", status);
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}

// 获取当前的token
GM_PUBLIC token_t* get_cur_token(gm_void_t)
{
    return g_token_stream.token_current;
}

// 重置当前的token
GM_PUBLIC gm_bool_t reset_cur_token(token_t *current)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == current, GM_FALSE);
    g_token_stream.token_current = current;
}

// 返回当前的token，并前进
GM_PUBLIC token_t* get_next_token(gm_void_t)
{
    gm_bool_t is_success = GM_FALSE;
    token_t* tail = g_token_stream.token_tail;
    token_t *current = g_token_stream.token_current;
    if(!current)
    {
        is_success = gen_tokens(TOKEN_GEN_NUM);
        if(!is_success)
        {
            // GM_DEBUG(LEXER_TAG, "gen_tokens fail\n");
            return GM_NULL;
        }

        if(tail)
        {
            g_token_stream.token_current = tail->next;
        }
    }

    current = g_token_stream.token_current;
    g_token_stream.token_current = current->next;

    // 最后一个current为空时，需要及时补充token
    if(!current->next)
    {
        tail = g_token_stream.token_tail;
        is_success = gen_tokens(TOKEN_GEN_NUM);
        if(!is_success)
        {
            // GM_DEBUG(LEXER_TAG, "gen_tokens fail\n");
            return GM_NULL;
        }

        if(tail)
        {
            g_token_stream.token_current = tail->next;
        }
    }

    return current;
}

// 希望下一个token是type类型，符合就前进
GM_PUBLIC gm_bool_t expect_token(LEXER_TOKEN_E type)
{
    if(g_token_stream.token_current->type == type)
    {
        get_next_token();
        return GM_TRUE;
    }

    GM_DEBUG(LEXER_TAG, "expect_token fail\n");
    return GM_FALSE;
}

// 把token添加到token流中
GM_LOCAL gm_bool_t token_stream_add(token_t* token)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == token, GM_FALSE);

    // token->next = g_token_stream.token_tail.next;
    if(!g_token_stream.token_head)
    {
        g_token_stream.token_head = token;
        g_token_stream.token_current = g_token_stream.token_head;
        g_token_stream.token_tail = g_token_stream.token_head;
    }
    else
    {
        //g_token_stream.token_current = g_token_stream.token_tail;
        g_token_stream.token_tail->next = token;
        g_token_stream.token_tail = token;
    }

    g_token_stream.token_count++;

    return GM_TRUE;
}

// 打印token流
GM_LOCAL gm_bool_t token_stream_print(gm_void_t)
{
    GM_PRINTF("\n-----------------token_stream_t-------------------\n");
    for(token_t *t = g_token_stream.token_head; t; t = t->next)
    {
        if(t->type == TOKEN_IDENTIFY)
        {
            GM_PRINTF("Identify   ");
        }
        else if(t->type >= TOKEN_RETURN && t->type <= TOKEN_STATIC)
        {
            GM_PRINTF("Keyword    ");
        }
        else if(t->type >= TOKEN_INT_CONST && t->type <= TOKEN_DOUBLE_CONST)
        {
            GM_PRINTF("ConstValue ");
        }
        else if(t->type >= TOKEN_ADD && t->type <= TOKEN_ASTERISK)
        {
            GM_PRINTF("Operator   ");
        }
        else if(t->type >= TOKEN_LBRACKET && t->type <= TOKEN_SEMICOLON)
        {
            GM_PRINTF("Separator  ");
        }

        GM_PRINTF("[%3d, %3d]:\"%s\"\n", t->line, t->column, t->text);
    }
    GM_PRINTF("-----------------------------------------------\n");

    return GM_TRUE;
}

// 是否为基础类型
GM_PUBLIC gm_bool_t token_is_base_type(LEXER_TOKEN_E type)
{
    if(TOKEN_INT <= type && type <= TOKEN_DOUBLE)
    {
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 检查是否是关键字
GM_LOCAL gm_int32_t get_keyword_index(gm_char_t *buff)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, -1);

    for(gm_int32_t i = 0; i < sizeof(keyword)/sizeof(keyword[0]); i++)
    {
        if(!GM_STRCMP(buff, keyword[i]))
        {
            GM_DEBUG(LEXER_TAG, "find keyword[%d] = %s\n", i, keyword[i]);
            return TOKEN_KEYWORD_START + i;
        }
    }

    return -1;
}

// 处理标识符
GM_LOCAL gm_enum_t handle_Identify(gm_char_t *buff,
    gm_size_t *offset, gm_size_t start, gm_size_t end)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, TOKEN_ERROR);
    GM_LOCAL_PARAM_CHECK(GM_NULL == offset, TOKEN_ERROR);
    GM_LOCAL_PARAM_CHECK(start >= end, TOKEN_ERROR);

    gm_size_t i = start;
    if(!check_is_identify_prefix(buff[i]))
    {
        return TOKEN_ERROR;
    }

    for(i++; i < end; i++)
    {
        if(!(check_is_identify_prefix(buff[i]) ||
             check_is_num_prefix(buff[i])))
        {
            break;
        }
    }
    if(i >= end)
    {
        return TOKEN_UNFINISH;
    }

    *offset = i - start;

    gm_char_t *text = gm_string_table_strdup(
        g_token_stream.string_pool,buff+start, *offset);

    token_t* token = create_token(TOKEN_IDENTIFY, text, *offset, GM_NULL);
    token_stream_add(token);

    GM_DEBUG(LEXER_TAG, "offset = %d, identify = %s\n", *offset, text);


    // 检查是否是关键字
    if(buff[start] != '_')
    {
        gm_int32_t keyword_index =  get_keyword_index(text);
        if(keyword_index >= TOKEN_KEYWORD_START)
        {
            token->type = keyword_index;
        }
    }

    return TOKEN_SUCCESS;
}



// 处理字符串常量
GM_LOCAL gm_enum_t handle_String(gm_char_t *buff,
    gm_size_t *offset, gm_size_t start, gm_size_t end)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, TOKEN_ERROR);
    GM_LOCAL_PARAM_CHECK(GM_NULL == offset, TOKEN_ERROR);
    GM_LOCAL_PARAM_CHECK(start >= end, TOKEN_ERROR);

    gm_size_t i = start;
    if(buff[i] != '\"')
    {
        return TOKEN_ERROR;
    }

    for(i++; i < end; i++ )
    {
        if(buff[i] == '\n')
        {
            break;
        }

        if(buff[i] == '\"')
        {
            break;
        }
    }

    if((i >= end) || (buff[i] != '\"'))
    {
        return TOKEN_UNFINISH;
    }

    *offset = i - start + 1;

    gm_char_t *text = gm_string_table_strdup(
        g_token_stream.string_pool, buff+start, *offset);

    token_t* token = create_token(TOKEN_STRING_CONST, text, *offset, text);
    token_stream_add(token);

    GM_DEBUG(LEXER_TAG, "offset = %d, string = %s\n", *offset, text);

    return TOKEN_SUCCESS;
}

// 字符串转整型
GM_LOCAL gm_int32_t string2number(gm_char_t *buff, gm_size_t size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, 0);

    gm_int32_t num = 0;
    gm_char_t *p = buff;
    for(gm_index_t i = 0; i < size; i++)
    {
        num = 10*num + p[i] - '0';
    }

    return num;
}

// 处理数字常量
GM_LOCAL gm_enum_t handle_Number(gm_char_t *buff,
    gm_size_t *offset, gm_size_t start, gm_size_t end)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == buff, TOKEN_ERROR);
    GM_LOCAL_PARAM_CHECK(GM_NULL == offset, TOKEN_ERROR);
    GM_LOCAL_PARAM_CHECK(start >= end, TOKEN_ERROR);

    gm_size_t i = 0;
    for(i = start; i < end; i++)
    {
        if(!check_is_num_prefix(buff[i]))
        {
            break;
        }
    }

    if(i >= end)
    {
        return TOKEN_UNFINISH;
    }

    *offset = i - start;

    gm_char_t *text = gm_string_table_strdup(
        g_token_stream.string_pool, buff+start, *offset);
    
    gm_int32_t value = string2number(text, *offset);
    token_t* token = create_token(TOKEN_INT_CONST, text, *offset, value);
    // token->type = TOKEN_INT_CONST;
    // token->text = text;
    // token->text_len = *offset;
    // token->data.int_data = value;

    token_stream_add(token);

     GM_DEBUG(LEXER_TAG, "offset = %d, number = %d\n",
        *offset, token->data.int_data);

    return TOKEN_SUCCESS;

}

// 处理运算符，未完善
GM_LOCAL gm_enum_t handle_Operator()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理分隔符，未完善
GM_LOCAL gm_enum_t handle_Separator()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 词法分析器过程
GM_LOCAL gm_bool_t lexer(lexer_file_t *lf)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == lf, TOKEN_ERROR);

    GM_DEBUG(LEXER_TAG, "start\n");

    gm_char_t tmp;
    gm_size_t token_offset = 0;
    gm_enum_t status = TOKEN_UNFINISH;
    gm_char_t *buff = lf->handle->buff;

    token_t *token = GM_NULL;
    while(lf->reentry && TOKEN_UNFINISH == status)
    {
        // buff 用完了，而且源文件还没有到末尾，可以再从源文件中读取一个 buff
        flush_lexer_buff(lf);

        // 消费 buff，词法分析
        for(; lf->handle->pos < lf->handle->used; lf->handle->pos++)
        {
            // 状态转换
            tmp = buff[lf->handle->pos];
            // 识别数字前缀
            if(check_is_num_prefix(tmp))
            {
                status = handle_Number(buff, &token_offset, 
                    lf->handle->pos, lf->handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个数字
                    GM_DEBUG(LEXER_TAG, "get number\n");

                    lf->handle->pos += token_offset;
                    g_column += token_offset;
                }
                break;
            }

            else if(check_is_identify_prefix(tmp))
            {
                status = handle_Identify(buff, &token_offset, 
                    lf->handle->pos, lf->handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个标识符
                    GM_DEBUG(LEXER_TAG, "get identify\n");

                    lf->handle->pos += token_offset;
                    g_column += token_offset;
                }
                break;
            }

            else if(tmp == '\"')
            {
                status = handle_String(buff, &token_offset, 
                    lf->handle->pos, lf->handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个字符串
                    GM_DEBUG(LEXER_TAG, "get string\n");
                    lf->handle->pos += token_offset;
                }
                break;
            }
            else if(tmp == '=')
            {
                token = create_token(TOKEN_ASSIGN, "=", 1, '=');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get operator = \"=\"\n");
                break;
            }
            else if(tmp == '+')
            {
                token = create_token(TOKEN_ADD, "+", 1, '+');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get operator = \"+\"\n");
                break;
            }
            else if(tmp == '-')
            {
                token = create_token(TOKEN_SUB, "-", 1, '-');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get operator = \"-\"\n");
                break;
            }
            else if(tmp == '(')
            {
                token = create_token(TOKEN_LBRACKET, "(", 1, '(');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \"(\"\n");
                break;
            }
            else if(tmp == ')')
            {
                token = create_token(TOKEN_RBRACKET, ")", 1, ')');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \")\"\n");
                break;
            }
            else if(tmp == '{')
            {
                token = create_token(TOKEN_LBRACE, "{", 1, '{');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \"{\"\n");
                break;
            }
            else if(tmp == '}')
            {
                token = create_token(TOKEN_RBRACE, "}", 1, '}');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \"}\"\n");
                break;
            }
            else if(tmp == ',')
            {
                token = create_token(TOKEN_COMMA, ",", 1, ',');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \",\"\n");
                break;
            }
            else if(tmp == ';')
            {
                token = create_token(TOKEN_SEMICOLON, ";", 1, ';');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;
                GM_DEBUG(LEXER_TAG, "get separator = \";\"\n");
                break;
            }
            else if(tmp == '*')
            {
                token = create_token(TOKEN_ASTERISK, "*", 1, '*');
                token_stream_add(token);
                status = TOKEN_SUCCESS;
                lf->handle->pos++;
                g_column++;
                GM_DEBUG(LEXER_TAG, "get separator = \"*\"\n");
                break;
            }
            else if(tmp == ' ' || tmp == '\r')
            {
                continue;
            }
            else if(tmp == '\n')
            {
                g_column = 1;
                g_line++;
            }
            else
            {
                status = TOKEN_ERROR;
                break;
            }
        }

        // 计算缓冲区中剩余的字符数量
        // gm_size_t buff_remain = lf->handle->used - lf->handle->pos;
        if(TOKEN_UNFINISH == status)
        {
            status = handle_lexer_buff_last_word(lf);
        }
    }

    // 无法从源文件中读取到完整的单词
    if(TOKEN_UNFINISH == status && lf->reentry)
    {
        GM_DEBUG(LEXER_TAG, "TOKEN_UNFINISH\n");
    }
    else if(!lf->reentry)
    {
        status = TOKEN_SUCCESS;

        token = create_token(TOKEN_EOF, "EOF", 3, GM_NULL);
        // token->type = TOKEN_EOF;
        // token->text = "EOF";
        // token->text_len = 3;
        token_stream_add(token);
        GM_DEBUG(LEXER_TAG, "source lexer success!\n\n");
    }

    // 词法分析有错误，停止分析，打印错误信息
    if(TOKEN_ERROR == status)
    {
        GM_DEBUG(LEXER_TAG, "TOKEN_ERROR\n");
    }

    GM_DEBUG(LEXER_TAG, "finish\n");

    return status;
}

// 初始化词法分析上下文
GM_PUBLIC gm_bool_t lexer_init(gm_char_t *file_name, gm_size_t buff_size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == file_name, GM_FALSE);

    g_lexer_file = lexer_file_create(file_name , GM_STRLEN(file_name), buff_size);
    if(!g_lexer_file)
    {
        GM_DEBUG(LEXER_TAG, "lexer_file_create fail\n");
        return GM_FALSE;
    }

    lexer_file_open(g_lexer_file);

    gm_bool_t is_success = token_stream_init(&g_token_stream);
    if(!is_success)
    {
        GM_DEBUG(LEXER_TAG, "token_stream_init fail\n");
        lexer_file_destroy(g_lexer_file);
        return GM_FALSE;
    }

    is_success = gen_tokens(TOKEN_GEN_NUM);
    if(!is_success)
    {
        // GM_DEBUG(LEXER_TAG, "gen_tokens fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}

// 销毁词法分析上下文
GM_PUBLIC gm_bool_t lexer_destroy(gm_void_t)
{
    lexer_file_destroy(g_lexer_file);
    token_stream_free(&g_token_stream);
}
