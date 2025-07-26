

// 词法分析器整体是一个状态机,不采用之前的一个大状态转换矩阵的方式实现，存储太多无用的
// 东西,而是采用一种大表跳小表的方式，比较常见


#include "lexer.h"

GM_LOCAL gm_char_t *keyword[] = 
{
    "if",
    "else",

    "for",
    "while",
    "break",

    "int",
    "return",

};

// 检查是否是关键字
GM_LOCAL gm_bool_t check_KeyWord(gm_char_t *buff)
{
    gm_bool_t ret_value = GM_FALSE;
    GM_PARAM_CHECK(GM_NULL == buff, ret_value);


    for(int i = 0; i < sizeof(keyword) / sizeof(keyword[0]); i++)
    {
        if(!GM_STRCMP(buff, keyword[i]))
        {
            GM_DEBUG(LEXER_TAG, "find keyword[%d] = %s\n", i, keyword[i]);
            ret_value = GM_TRUE;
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
    if(i < end)
    {
        ret_value = TOKEN_SUCCESS;
    }
    else
    {
        ret_value = TOKEN_CONTINUE;
    }

    *offset = i - start;

    gm_char_t identify[100] = {0};

    GM_MEMCPY(identify, buff+start, *offset);

    GM_DEBUG(LEXER_TAG, "offset = %d, identify = %s\n", *offset, identify);

    // 检查是否是关键字
    if(buff[start] != '_')
    {
        check_KeyWord(identify);
    }


    return ret_value;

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
        ret_value = TOKEN_CONTINUE;
    }

    *offset = i - start + 1;

    gm_char_t string[100] = {0};

    GM_MEMCPY(string, buff+start, *offset);

    GM_DEBUG(LEXER_TAG, "offset = %d, string = %s\n", *offset, string);


    return ret_value;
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
    if(i < end)
    {
        ret_value = TOKEN_SUCCESS;
    }
    else
    {
        ret_value = TOKEN_CONTINUE;
    }

    *offset = i - start;

    gm_char_t number[100] = {0};

    GM_MEMCPY(number, buff+start, *offset);

    GM_DEBUG(LEXER_TAG, "offset = %d, number = %s\n", *offset, number);



    return ret_value;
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
gm_bool_t BuffManager_Destroy(BuffManager *pManager)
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

        BuffManager_Destroy(pManager->buff_handle);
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
gm_bool_t FileManager_Destroy(FileManager *pManager)
{
    GM_PARAM_CHECK(GM_NULL == pManager, GM_FALSE);

    BuffManager_Destroy(pManager->buff_handle);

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
    gm_bool_t status = TOKEN_CONTINUE;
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
    
    gm_enum_t status = TOKEN_CONTINUE;

    gm_char_t tmp;


    for(; pManager->reentry && TOKEN_CONTINUE == status; )
    {
        // buff 用完了，而且源文件还没有到末尾，可以再从源文件中读取一个 buff
        flush_file_buff(pManager);

        // 消费 buff，词法分析
        for(; pManager->buff_handle->pos < pManager->buff_handle->used; pManager->buff_handle->pos++)
        {
            // 状态转换
            tmp = pManager->buff_handle->buff[pManager->buff_handle->pos];
            // 识别数字前缀
            if(tmp >= '0' && tmp <= '9')
            {
                status = handle_Number(pManager->buff_handle->buff, &token_offset, 
                    pManager->buff_handle->pos, pManager->buff_handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个数字
                    GM_DEBUG(LEXER_TAG, "get number\n");

                    pManager->buff_handle->pos += token_offset;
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

            else if((tmp == '_') || (tmp >= 'a' && tmp <= 'z') 
                || (tmp >= 'A' && tmp <= 'Z'))
            {
                status = handle_Identify(pManager->buff_handle->buff, &token_offset, 
                    pManager->buff_handle->pos, pManager->buff_handle->used);
                if(TOKEN_SUCCESS == status)
                {
                    // token收入一个数字
                    GM_DEBUG(LEXER_TAG, "get identify\n");

                    pManager->buff_handle->pos += token_offset;
                }
                break;
            }

            else if(tmp == '=')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get operator = \"=\"\n");
                break;
            }
            else if(tmp == '+')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get operator = \"+\"\n");
                break;
            }

            else if(tmp == '(')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get separator = \"(\"\n");
                break;
            }
            else if(tmp == ')')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get separator = \")\"\n");
                break;
            }
            else if(tmp == '{')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get separator = \"{\"\n");
                break;
            }
            else if(tmp == '}')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get separator = \"}\"\n");
                break;
            }
            else if(tmp == ',')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get separator = \",\"\n");
                break;
            }

            else if(tmp == ';')
            {
                pManager->buff_handle->pos++;
                status = TOKEN_SUCCESS;
                GM_DEBUG(LEXER_TAG, "get separator = \";\"\n");
                break;
            }

            else if(tmp == ' ' || tmp == '\r' || tmp == '\n')
            {

            }



            else
            {
                status = TOKEN_ERROR;
                break;
            }

        }

        // 计算缓冲区中剩余的字符数量
        buff_remain = pManager->buff_handle->used - pManager->buff_handle->pos;

        if(TOKEN_CONTINUE == status)
        {
            status = handle_file_buff_last_word(pManager);
        }
    }

    // 无法从源文件中读取到完整的单词
    if(TOKEN_CONTINUE == status)
    {
        GM_DEBUG(LEXER_TAG, "TOKEN_CONTINUE\n");
    }

    // 词法分析有错误，停止分析，打印错误信息
    if(TOKEN_ERROR == status)
    {
        GM_DEBUG(LEXER_TAG, "TOKEN_ERROR\n");
    }

    GM_DEBUG(LEXER_TAG, "finish\n");

    return status;
}

