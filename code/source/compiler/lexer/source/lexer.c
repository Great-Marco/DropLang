

// 词法分析器整体是一个状态机,不采用之前的一个大状态转换矩阵的方式实现，存储太多无用的
// 东西,而是采用一种大表跳小表的方式，比较常见


#include "lexer.h"

GM_LOCAL TokenStream g_token_stream = {0};
GM_LOCAL FileManager *g_File = GM_NULL;
GM_LOCAL gm_size_t g_line = 1;
GM_LOCAL gm_size_t g_column = 1;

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


GM_PUBLIC gm_bool_t token_stream_init(TokenStream *s)
{
    gm_bool_t ret_value = GM_FALSE;
    GM_PARAM_CHECK(GM_NULL == s, GM_FALSE);
    gm_region_t *r = GM_NULL;
    gm_string_table_t *t = GM_NULL;

    r = gm_region_create(REGION_SIZE);

    t = gm_string_table_create();

    s->token_head = GM_NULL;
    s->token_current = s->token_head;
    s->token_tail = s->token_head;
    s->token_pool = r;
    s->string_pool = t;
    s->token_count = 0;

    return GM_TRUE;
}

GM_PUBLIC gm_bool_t token_stream_free(TokenStream *s)
{
    GM_PARAM_CHECK(GM_NULL == s, GM_FALSE);

    gm_region_destroy(s->token_pool);
    gm_string_table_destroy(s->string_pool);

    return GM_TRUE;
}


Token* lexer_alloc_token(gm_void_t)
{   
    Token *t = GM_NULL;
    t = gm_region_alloc(g_token_stream.token_pool, sizeof(Token));
    if(GM_NULL == t)
    {
        GM_DEBUG(LEXER_TAG, "t gm_region_alloc fail\n");
        return GM_NULL;
    }
    GM_MEMSET((gm_void_t*)t, 0, sizeof(Token));
    t->line = g_line;
    t->column = g_column;

    return t;
}


GM_LOCAL gm_bool_t gen_tokens(gm_size_t n)
{
    gm_index_t i = 0;
    gm_enum_t status = TOKEN_SUCCESS;

    if((GM_FALSE == g_File->reentry) &&
       (GM_TRUE == g_File->eof_reached))
    {
        return GM_FALSE;
    }

    for(i = 0; i < n && g_File->reentry; i++)
    {
        status = lexer(g_File);
        if(TOKEN_SUCCESS != status)
        {
            GM_DEBUG(LEXER_TAG, "status = %d\n", status);
            return GM_FALSE;
        }
    }

    return GM_TRUE;
}

GM_PUBLIC Token* get_cur_token(gm_void_t)
{
    return g_token_stream.token_current;
}

GM_PUBLIC gm_bool_t reset_cur_token(Token *current)
{
    GM_PARAM_CHECK(GM_NULL == current, GM_FALSE);
    g_token_stream.token_current = current;
}


// 返回当前的token，并前进
GM_PUBLIC Token* get_next_token(gm_void_t)
{
    gm_bool_t status = GM_FALSE;
    Token *current = g_token_stream.token_current;
    Token* tail = g_token_stream.token_tail;

    if(GM_NULL == current)
    {
        status = gen_tokens(TOKEN_GEN_NUM);
        if(GM_FALSE == status)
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
    if(GM_NULL == current->next)
    {
        tail = g_token_stream.token_tail;
        status = gen_tokens(TOKEN_GEN_NUM);
        if(GM_FALSE == status)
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
GM_PUBLIC gm_bool_t expect_token(LEXER_TOKEN type)
{
    if(g_token_stream.token_current->type == type)
    {
        get_next_token();
        return GM_TRUE;
    }

    GM_DEBUG(LEXER_TAG, "expect_token fail\n");
    return GM_FALSE;
}



GM_LOCAL gm_bool_t token_stream_add(Token* token)
{
    GM_PARAM_CHECK(GM_NULL == token, GM_FALSE);

    // token->next = g_token_stream.token_tail.next;
    if(GM_NULL == g_token_stream.token_head)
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



GM_LOCAL gm_bool_t token_stream_print(gm_void_t)
{
    Token *t = GM_NULL;
    printf("\n-----------------TokenStream-------------------\n");
    for(t = g_token_stream.token_head; t; t = t->next)
    {
        if(t->type == TOKEN_IDENTIFY)
        {
            printf("Identify   ");
        }
        else if(t->type >= TOKEN_RETURN && t->type <= TOKEN_STATIC)
        {
            printf("Keyword    ");
        }
        else if(t->type >= TOKEN_INT_CONST && t->type <= TOKEN_DOUBLE_CONST)
        {
            printf("ConstValue ");
        }
        else if(t->type >= TOKEN_ADD && t->type <= TOKEN_ASTERISK)
        {
            printf("Operator   ");
        }
        else if(t->type >= TOKEN_LBRACKET && t->type <= TOKEN_SEMICOLON)
        {
            printf("Separator  ");
        }

        printf("[%3d, %3d]:\"%s\"\n", t->line, t->column, t->text);
    }
    printf("-----------------------------------------------\n");

    return GM_TRUE;
}

// 是否为基础类型
GM_PUBLIC gm_bool_t token_is_base_type(LEXER_TOKEN type)
{
    if(TOKEN_INT <= type && type <= TOKEN_DOUBLE)
    {
        return GM_TRUE;
    }

    return GM_FALSE;
}



// 检查是否是关键字
GM_LOCAL gm_int32_t check_KeyWord(gm_char_t *buff)
{
    gm_int32_t ret_value = -1;
    GM_PARAM_CHECK(GM_NULL == buff, ret_value);

    for(int i = 0; i < sizeof(keyword) / sizeof(keyword[0]); i++)
    {
        if(!GM_STRCMP(buff, keyword[i]))
        {
            GM_DEBUG(LEXER_TAG, "find keyword[%d] = %s\n", i, keyword[i]);
            ret_value = i + TOKEN_KEYWORD_START;
            break;
        }
    }

    return ret_value;
}

// 处理关键字
GM_LOCAL gm_bool_t handle_KeyWord() 
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}


// 处理标识符
GM_LOCAL gm_enum_t handle_Identify(gm_char_t *buff, gm_size_t *offset,
    gm_size_t start, gm_size_t end)
{
    gm_size_t i = 0;
    gm_enum_t ret_value = TOKEN_ERROR;

    GM_PARAM_CHECK(GM_NULL == buff, ret_value);
    GM_PARAM_CHECK(GM_NULL == offset, ret_value);
    GM_PARAM_CHECK(start >= end, ret_value);

    i = start;
    if( (buff[i] == '_') || 
        (buff[i] >= 'a' && buff[i] <= 'z') ||
        (buff[i] >= 'A' && buff[i] <= 'Z'))
    {
        
    }
    else
    {
        return TOKEN_ERROR;
    }

    for(i++; i < end; i++)
    {
        if(!((buff[i] >= 'a' && buff[i] <= 'z') ||
             (buff[i] >= 'A' && buff[i] <= 'Z') ||
             (buff[i] >= '0' && buff[i] <= '9') ||
             (buff[i] == '_')))
        {

            break;
        }
    }
    if(i >= end)
    {
        return TOKEN_UNFINISH;
    }

    *offset = i - start;

    gm_char_t identify[100] = {0};

    GM_MEMCPY(identify, buff+start, *offset);

    GM_DEBUG(LEXER_TAG, "offset = %d, identify = %s\n", *offset, identify);

    Token* token = lexer_alloc_token();
    gm_char_t *text = gm_string_table_strdup(g_token_stream.string_pool, buff+start, *offset);
    // GM_MEMCPY(text, buff+start, *offset);
    // text[*offset] = '\0';

    token->type = TOKEN_IDENTIFY;
    token->text = text;
    token->text_len = *offset;

    token_stream_add(token);


    // 检查是否是关键字
    if(buff[start] != '_')
    {
        gm_int32_t keyword_index =  check_KeyWord(identify);
        if(keyword_index >= TOKEN_KEYWORD_START)
        {
            token->type = keyword_index;
        }
    }

    return TOKEN_SUCCESS;
}


// 处理变量或者函数名
GM_LOCAL gm_enum_t handle_Variable()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理字符串常量
GM_LOCAL gm_enum_t handle_String(gm_char_t *buff, gm_size_t *offset,
    gm_size_t start, gm_size_t end)
{
    gm_size_t i = 0;
    gm_enum_t ret_value = TOKEN_ERROR;

    GM_PARAM_CHECK(GM_NULL == buff, ret_value);
    GM_PARAM_CHECK(GM_NULL == offset, ret_value);
    GM_PARAM_CHECK(start >= end, ret_value);

    i = start;
    if(buff[i] != '\"')
    {
        return ret_value;
    }

    for(i++; i < end; i++ )
    {
        if(buff[i] == '\n')
        {
            ret_value = TOKEN_ERROR;
            break;
        }

        if(buff[i] == '\"')
        {
            ret_value = TOKEN_SUCCESS;
            break;
        }
    }

    if(i < end && buff[i] == '\"')
    {
        ret_value = TOKEN_SUCCESS;
    }
    else
    {
        ret_value = TOKEN_UNFINISH;
    }

    *offset = i - start + 1;

    gm_char_t string[100] = {0};

    GM_MEMCPY(string, buff+start, *offset);

    GM_DEBUG(LEXER_TAG, "offset = %d, string = %s\n", *offset, string);

    Token* token = lexer_alloc_token();
    gm_char_t *text = gm_string_table_strdup(g_token_stream.string_pool, buff+start, *offset);
    token->type = TOKEN_STRING_CONST;
    token->text = text;
    token->text_len = *offset;
    token->data.string_data = text;

    token_stream_add(token);

    return ret_value;
}

GM_LOCAL gm_int32_t string2number(gm_char_t *buff, gm_size_t size)
{
    GM_PARAM_CHECK(GM_NULL == buff, 0);
    gm_int32_t num = 0;
    gm_char_t *p = buff;

    for(gm_index_t i = 0; i < size; i++)
    {
        num = 10*num + p[i] - '0';
    }

    return num;
}

// 处理数字常量
GM_LOCAL gm_enum_t handle_Number(gm_char_t *buff, gm_size_t *offset,
    gm_size_t start, gm_size_t end)
{
    gm_size_t i = 0;
    gm_enum_t ret_value = TOKEN_ERROR;


    GM_PARAM_CHECK(GM_NULL == buff, ret_value);
    GM_PARAM_CHECK(GM_NULL == offset, ret_value);
    GM_PARAM_CHECK(start >= end, ret_value);


    for(i = start; i < end; i++)
    {
        if(!(buff[i] >= '0' && buff[i] <= '9'))
        {
            ret_value = TOKEN_ERROR;
            break;
        }
    }

    if(i >= end)
    {
        return TOKEN_UNFINISH;
    }

    *offset = i - start;

    gm_char_t number[100] = {0};

    GM_MEMCPY(number, buff+start, *offset);

    GM_DEBUG(LEXER_TAG, "offset = %d, number = %s\n", *offset, number);

    Token* token = lexer_alloc_token();
    gm_char_t *text = gm_string_table_strdup(g_token_stream.string_pool, buff+start, *offset);
    // GM_MEMCPY(text, buff+start, *offset);
    // text[*offset] = '\0';

    token->type = TOKEN_INT_CONST;
    token->text = text;
    token->text_len = *offset;
    token->data.int_data = string2number(text, *offset);

    token_stream_add(token);

    return TOKEN_SUCCESS;

}

// 处理运算符
GM_LOCAL gm_enum_t handle_Operator()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理分隔符
GM_LOCAL gm_enum_t handle_Separator()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}



// 获取源码字符
GM_PUBLIC gm_size_t readSource(gm_char_t *file, gm_char_t *buff, 
    gm_size_t size, gm_size_t offset)
{
    gm_size_t read_bytes = 0;

    GM_PARAM_CHECK(GM_NULL == file, read_bytes);
    GM_PARAM_CHECK(GM_NULL == buff, read_bytes);

    // 打开文件
    FILE *fp = fopen(file, "rb");
    if(!fp)
    {
        GM_DEBUG(LEXER_TAG, "%s is not exist\n", file);
        return read_bytes;
    }

    GM_DEBUG(LEXER_TAG, "size = %d, offset = %d\n", size, offset);

    // 偏移 offset
    gm_bool_t ret = fseek(fp, offset, SEEK_SET);
    if(ret)
    {
        GM_DEBUG(LEXER_TAG, "fseek fail, offset = %d\n", offset);
        return read_bytes;
    }

    // 先清空 buff
    GM_MEMSET((void*)buff, 0, size);

    // 读取 size 个字节到buff，预处理已经解决中文半字问题，全部都是单个字符
    read_bytes = fread((void*)buff, sizeof(gm_char_t), size , fp);

    if(read_bytes < size)
    {
        if(feof(fp))
        {
            GM_DEBUG(LEXER_TAG, "%s read_bytes = %d, has read end\n", file, read_bytes);
            buff[read_bytes] = 0;
        }
        if(ferror(fp))
        {
            GM_DEBUG(LEXER_TAG, "%s fread error\n", file);
            read_bytes = 0;
        }
    }
    else
    {
        GM_DEBUG(LEXER_TAG, "%s read_bytes = %d\n", file, read_bytes);
    }

    printf("%s\n", buff);
    GM_DEBUG(LEXER_TAG, "buff_len = %d\n", strlen(buff));

    // 关闭文件
    fclose(fp);

    return read_bytes;

}


// 创建一个 BuffManager
BuffManager* BuffManager_Create(gm_size_t buff_size)
{
    BuffManager *pManager = GM_NULL;

    pManager = (BuffManager*)GM_MALLOC(sizeof(BuffManager));
    if(!pManager)
    {
        GM_DEBUG(LEXER_TAG, "pManager GM_MALLOC fail\n");
        return GM_NULL;
    }

    pManager->buff = (gm_char_t*)GM_MALLOC(buff_size+1);
    if(!pManager->buff)
    {

        GM_DEBUG(LEXER_TAG, "pManager->buff GM_MALLOC fail\n");
        GM_FREE(pManager);
        return GM_NULL;
    }

    GM_MEMSET(pManager->buff, 0, buff_size+1);

    pManager->pos = 0;
    pManager->used = 0;
    pManager->capacity = buff_size;

    return pManager;
}

// 销毁一个 BuffManager
gm_bool_t BuffManager_Release(BuffManager *pManager)
{
    GM_PARAM_CHECK(GM_NULL == pManager, GM_FALSE);

    GM_FREE(pManager->buff);
    GM_FREE(pManager);

    return GM_TRUE;
}

// 创建一个 BuffManager
FileManager* FileManager_Create(const gm_char_t *file_name, 
    gm_size_t len, gm_size_t buff_size)
{
    FileManager *pManager = GM_NULL;

    GM_PARAM_CHECK(GM_NULL == file_name, GM_NULL);

    pManager = (FileManager*)GM_MALLOC(sizeof(BuffManager));
    if(!pManager)
    {
        GM_DEBUG(LEXER_TAG, "pManager GM_MALLOC fail\n");
        return GM_NULL;
    }

    pManager->buff_handle = BuffManager_Create(buff_size);
    if(!pManager->buff_handle)
    {
        GM_DEBUG(LEXER_TAG, "pManager->buff_handle GM_MALLOC fail\n");

        GM_FREE(pManager);
        return GM_NULL;
    }

    pManager->file_name = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t)*(len+1));
    if(!pManager->file_name)
    {
        GM_DEBUG(LEXER_TAG, "pManager->file_name GM_MALLOC fail\n");

        BuffManager_Release(pManager->buff_handle);
        GM_FREE(pManager);
        return GM_NULL;
    }

    pManager->offset = 0;
    pManager->reentry = GM_TRUE;
    pManager->eof_reached = GM_FALSE;
    GM_MEMCPY(pManager->file_name, file_name, sizeof(gm_char_t)*len);
    pManager->file_name[len] = 0;

    return pManager;
}

// 销毁一个 BuffManager
gm_bool_t FileManager_Release(FileManager *pManager)
{
    GM_PARAM_CHECK(GM_NULL == pManager, GM_FALSE);

    BuffManager_Release(pManager->buff_handle);

    GM_FREE(pManager->file_name);

    GM_FREE(pManager);

    return GM_TRUE;
}


// 读取文件到缓冲区
gm_bool_t flush_file_buff(FileManager *pManager)
{
    GM_PARAM_CHECK(GM_NULL == pManager, 0);

    gm_size_t read_bytes = 0;
    gm_size_t need_read_bytes = 0;
    gm_char_t *read_buff = GM_NULL;

    read_buff = pManager->buff_handle->buff + pManager->buff_handle->used;
    need_read_bytes = pManager->buff_handle->capacity - pManager->buff_handle->used;

    if(!pManager->eof_reached && need_read_bytes)
    {
        read_bytes = readSource(pManager->file_name, read_buff, 
            need_read_bytes, pManager->offset);

        if(read_bytes < need_read_bytes)
        {
            pManager->eof_reached = GM_TRUE;
            // if(buff_used == 0 && buff_pos)
            // {
            //     buff_pos = 0;   // 重置，读取下一个源文件
            //     break;
            // }
        }

        // 计算偏移量
        pManager->buff_handle->pos = 0;
        pManager->buff_handle->used += read_bytes;
        pManager->offset += read_bytes;
    }

    return GM_TRUE;
}



// 处理缓冲区最后的一个单词
gm_bool_t handle_file_buff_last_word(FileManager *pManager)
{
    GM_PARAM_CHECK(GM_NULL == pManager, TOKEN_ERROR);
    
    gm_size_t buff_remain = 0;
    gm_bool_t status = TOKEN_UNFINISH;
    BuffManager *p_handle = pManager->buff_handle;

    buff_remain = p_handle->used - p_handle->pos;

    if(!pManager->eof_reached)
    {
        // 把未完成识别的字符串拷贝到 buff 开头
        if(buff_remain)
        {
            GM_MEMMOVE(p_handle->buff, p_handle->buff+ p_handle->pos, buff_remain);
        }

        // 重置 buff 标志
        p_handle->pos = 0;
        p_handle->used = buff_remain;
        pManager->reentry = GM_TRUE;
    }
    else
    {
        if(buff_remain == 0)
        {
            // buff_remain == 0, 说明源文件分析完成了
            pManager->reentry = GM_FALSE;
            GM_DEBUG(LEXER_TAG, "source parse success\n");
        }
        else
        {
            // buff_remain > 0, 说明源文件中末尾有单词没有正确结束
            status = TOKEN_ERROR;
            pManager->reentry = GM_FALSE;
            GM_DEBUG(LEXER_TAG, "source parse fail\n");
        }
    }

    return status;
}



// 词法分析器过程
GM_PUBLIC gm_bool_t lexer(FileManager *pManager)
{
    GM_DEBUG(LEXER_TAG, "start\n");

    GM_PARAM_CHECK(GM_NULL == pManager, TOKEN_ERROR);

    gm_char_t *buff = pManager->buff_handle->buff;
    GM_LOCAL gm_size_t buff_pos = 0;
    GM_LOCAL gm_size_t buff_used = 0;
    GM_LOCAL gm_bool_t reentry = GM_TRUE;
    GM_LOCAL gm_bool_t eof_reached = GM_FALSE;

    gm_size_t read_bytes = 0;
    gm_size_t token_offset = 0;
    gm_size_t buff_remain = 0;
    
    gm_enum_t status = TOKEN_UNFINISH;

    gm_char_t tmp;
    Token *token = GM_NULL;

    for(; pManager->reentry && TOKEN_UNFINISH == status; )
    {
        // buff 用完了，而且源文件还没有到末尾，可以再从源文件中读取一个 buff
        flush_file_buff(pManager);

        // 消费 buff，词法分析
        for(; pManager->buff_handle->pos < pManager->buff_handle->used; pManager->buff_handle->pos++)
        {
            // 状态转换
            tmp = pManager->buff_handle->buff[pManager->buff_handle->pos];
            // 识别数字前缀
            if(is_num_prefix(tmp))
            {
                status = handle_Number(pManager->buff_handle->buff, &token_offset, 
                    pManager->buff_handle->pos, pManager->buff_handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个数字
                    GM_DEBUG(LEXER_TAG, "get number\n");

                    pManager->buff_handle->pos += token_offset;
                    g_column += token_offset;
                }
                break;
            }

            else if(is_identify_prefix(tmp))
            {
                status = handle_Identify(pManager->buff_handle->buff, &token_offset, 
                    pManager->buff_handle->pos, pManager->buff_handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个数字
                    GM_DEBUG(LEXER_TAG, "get identify\n");

                    pManager->buff_handle->pos += token_offset;
                    g_column += token_offset;
                }
                break;
            }

            else if(tmp == '\"')
            {
                status = handle_String(pManager->buff_handle->buff, &token_offset, 
                    pManager->buff_handle->pos, pManager->buff_handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个数字
                    GM_DEBUG(LEXER_TAG, "get string\n");

                    pManager->buff_handle->pos += token_offset;
                }
                break;
            }

            else if(tmp == '=')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_ASSIGN;
                token->data.char_data = '=';
                token->text = "=";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get operator = \"=\"\n");
                break;
            }
            else if(tmp == '+')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_ADD;
                token->data.char_data = '+';
                token->text = "+";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get operator = \"+\"\n");
                break;
            }
            else if(tmp == '-')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_SUB;
                token->data.char_data = '-';
                token->text = "-";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get operator = \"-\"\n");
                break;
            }

            else if(tmp == '(')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_LBRACKET;
                token->data.char_data = '(';
                token->text = "(";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \"(\"\n");
                break;
            }
            else if(tmp == ')')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_RBRACKET;
                token->data.char_data = ')';
                token->text = ")";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \")\"\n");
                break;
            }
            else if(tmp == '{')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_LBRACE;
                token->data.char_data = '{';
                token->text = "{";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \"{\"\n");
                break;
            }
            else if(tmp == '}')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_RBRACE;
                token->data.char_data = '}';
                token->text = "}";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \"}\"\n");
                break;
            }
            else if(tmp == ',')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_COMMA;
                token->data.char_data = ',';
                token->text = ",";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;

                GM_DEBUG(LEXER_TAG, "get separator = \",\"\n");
                break;
            }

            else if(tmp == ';')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_SEMICOLON;
                token->data.char_data = ';';
                token->text = ";";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;
                GM_DEBUG(LEXER_TAG, "get separator = \";\"\n");
                break;
            }

            else if(tmp == '*')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;

                token = lexer_alloc_token();
                token->type = TOKEN_ASTERISK;
                token->data.char_data = '*';
                token->text = "*";
                token->text_len = 1;
                token_stream_add(token);
                g_column++;
                GM_DEBUG(LEXER_TAG, "get separator = \"*\"\n");
                break;
            }

            else if(tmp == ' ' || tmp == '\r')
            {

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
        buff_remain = pManager->buff_handle->used - pManager->buff_handle->pos;

        if(TOKEN_UNFINISH == status)
        {
            status = handle_file_buff_last_word(pManager);
        }
    }

    // 无法从源文件中读取到完整的单词
    if(TOKEN_UNFINISH == status && pManager->reentry)
    {
        GM_DEBUG(LEXER_TAG, "TOKEN_UNFINISH\n");
    }
    else if(!pManager->reentry)
    {
        status = TOKEN_SUCCESS;

        token = lexer_alloc_token();
        token->type = TOKEN_EOF;
        token->text = "EOF";
        token->text_len = 3;
        token_stream_add(token);
        GM_DEBUG(LEXER_TAG, "parse done\n");
     }

    // 词法分析有错误，停止分析，打印错误信息
    if(TOKEN_ERROR == status)
    {
        GM_DEBUG(LEXER_TAG, "TOKEN_ERROR\n");
    }

    GM_DEBUG(LEXER_TAG, "finish\n");

    return status;
}

GM_PUBLIC gm_bool_t lexer_init(gm_void_t)
{
    char file_name [] = "E:/work/DropLang/code/test/unit_test/test_lexer.c";
    g_File = FileManager_Create(file_name , strlen(file_name), 50);

    token_stream_init(&g_token_stream);

    gm_bool_t status = gen_tokens(TOKEN_GEN_NUM);
    if(GM_FALSE == status)
    {
        // GM_DEBUG(LEXER_TAG, "gen_tokens fail\n");
        return GM_FALSE;
    }

    return GM_TRUE;
}

GM_PUBLIC gm_bool_t lexer_destroy(gm_void_t)
{
    FileManager_Release(g_File);
    token_stream_free(&g_token_stream);
}


GM_PUBLIC gm_bool_t lexer_run(gm_void_t)
{
    lexer_init();

    Token *token = GM_NULL;

    // for( ; 1;)
    // {
    //     token = get_next_token();
    //     if(GM_NULL == token)
    //     {
    //         // GM_DEBUG(LEXER_TAG, "token get_next_token fail\n");
    //         break;
    //     }
    //     GM_DEBUG(LEXER_TAG, "token is %s\n", token->text);
    // }

    // token = get_next_token();

    // for(int i = 0; i < 5; i++)
    // {
    //     Token *token1 = get_next_token();
    //     if(GM_NULL == token1)
    //     {
    //         // GM_DEBUG(LEXER_TAG, "token get_next_token fail\n");
    //         break;
    //     }
    //     GM_DEBUG(LEXER_TAG, "token is %s\n", token1->text);
    // }

    // reset_cur_token(token);
    // for( ; 1;)
    // {
    //     token = get_next_token();
    //     if(GM_NULL == token)
    //     {
    //         // GM_DEBUG(LEXER_TAG, "token get_next_token fail\n");
    //         break;
    //     }
    //     GM_DEBUG(LEXER_TAG, "token is %s\n", token->text);
    // }

    expect_token(TOKEN_INT);
    expect_token(TOKEN_IDENTIFY);
    for( ; 1;)
    {
        token = get_next_token();
        if(GM_NULL == token)
        {
            // GM_DEBUG(LEXER_TAG, "token get_next_token fail\n");
            break;
        }
        GM_DEBUG(LEXER_TAG, "token is %s\n", token->text);
    }

    token_stream_print();
    GM_DEBUG(LEXER_TAG, "token count = %d\n", g_token_stream.token_count);

    lexer_destroy();
}

