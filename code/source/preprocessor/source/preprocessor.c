/**********************************************************
 * 文件名称: preprocessor.c
 * 文件功能: 预处理阶段的具体实现
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 把源程序中的字符读到缓冲区中
 * 2. 从缓冲区中，读取一个逻辑行，处理注释和续行符
 * 3. 把处理好的逻辑行送入行处理器，得到一个处理好的行
 * 4. 循环直到所有的行都处理完
 * 
 * 【性能考虑】
 * 1. 源程序的读取采用缓冲区
 * 2. 每一行的处理结果写入采用文件缓冲区
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


// 执行整个预处理过程
#include "preprocessor.h"


// 创建文件读缓冲区
GM_LOCAL file_read_buff_t* file_read_buff_create(gm_char_t *name,
    gm_size_t buff_size)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == name, GM_NULL);

    file_read_buff_t *fb_read = GM_NULL;
    fb_read = (file_read_buff_t*)GM_MALLOC(sizeof(file_read_buff_t));
    if(GM_NULL == fb_read)
    {
        GM_DEBUG(PPCS_TAG, "fb_read GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)fb_read, 0, sizeof(file_read_buff_t));

    fb_read->buff = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * buff_size);
    if(GM_NULL == fb_read->buff)
    {
        GM_DEBUG(PPCS_TAG, "fb_read->buff GM_MALLOC fail\n");
        GM_FREE(fb_read);
        return GM_NULL;
    }

    fb_read->name = name;
    fb_read->capacity = buff_size;

    return fb_read;
}

// 打开文件读缓冲区
GM_LOCAL gm_bool_t file_read_buff_open(file_read_buff_t *fb_read)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_read, GM_FALSE);

    if(fb_read->is_open)
    {
        return GM_TRUE;
    }

    fb_read->handle = fopen(fb_read->name, "rb");
    if(GM_NULL == fb_read->handle)
    {
        GM_DEBUG(PPCS_TAG, "fb_read->handle fopen fail\n");
        return GM_FALSE;
    }

    fb_read->is_open = GM_TRUE;

    return GM_TRUE;
}

// 关闭文件读缓冲区
GM_LOCAL gm_bool_t file_read_buff_close(file_read_buff_t *fb_read)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_read, GM_FALSE);

    if(fb_read->is_open)
    {
        fclose(fb_read->handle);
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 填充文件读缓冲区
GM_LOCAL gm_bool_t file_read_buff_fill(file_read_buff_t *fb_read)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_read, GM_FALSE);

    if(fb_read->reach_eof || GM_FALSE == fb_read->is_open)
    {
        return GM_FALSE;
    }

    // 不考虑先清空缓冲区后再读
    gm_size_t read_bytes = 0;
    read_bytes = fread(fb_read->buff, sizeof(gm_char_t),fb_read->capacity, fb_read->handle);
    if(read_bytes == 0)
    {
        // 到达文件末尾了
        fb_read->reach_eof = GM_TRUE;
    }

    fb_read->pos = 0;
    fb_read->size = read_bytes;

    return GM_TRUE;
}

// 销毁文件读缓冲区
GM_LOCAL gm_bool_t file_read_buff_destroy(file_read_buff_t *fb_read)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_read, GM_FALSE);

    file_read_buff_close(fb_read);
    GM_FREE(fb_read->buff);
    GM_FREE(fb_read);
    fb_read = GM_NULL;

    return GM_TRUE;
}

// 获取下一个字符，前进
GM_LOCAL gm_char_t get_next_char(file_read_buff_t *fb_read)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_read, EOF);

    // 读缓冲区用完了，需要重新填充
    if(fb_read->pos >= fb_read->size)
    {
        file_read_buff_fill(fb_read);
    }

    // 填充后还是用完了，说明全部读取完了
    if(fb_read->pos >= fb_read->size)
    {
        return EOF;
    }

    return fb_read->buff[fb_read->pos++];
}

// 预读一个字符，不前进
GM_LOCAL gm_char_t peek_char(file_read_buff_t *fb_read)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == fb_read, EOF);

    // 读缓冲区用完了，需要重新填充
    if(fb_read->pos >= fb_read->size)
    {
        file_read_buff_fill(fb_read);
    }

    // 填充后还是用完了，说明全部读取完了
    if(fb_read->pos >= fb_read->size)
    {
        return EOF;
    }

    return fb_read->buff[fb_read->pos];
}

// 处理续行符
GM_LOCAL gm_bool_t handle_line_continuation(ppcs_context_t *ppcs, gm_char_t ch)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    if(ch == '\\' && !ppcs->state.in_comment
        && !ppcs->state.in_char && !ppcs->state.in_string)
    {
        get_next_char(ppcs->fb_read); // 消耗续行符

        ppcs->state.in_continuation = GM_TRUE;
        return GM_TRUE;
    }

    return GM_FALSE;
}

// 处理注释
GM_LOCAL gm_bool_t handle_comment(ppcs_context_t *ppcs,
    gm_char_t ch, gm_char_t *output)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);
    GM_LOCAL_PARAM_CHECK(GM_NULL == output, GM_FALSE);

    if(ppcs->state.in_comment)
    {
        // 在多行注释中
        if(ch == '*' && peek_char(ppcs->fb_read) == '/')
        {
            // 注释结束
            get_next_char(ppcs->fb_read);

            ppcs->state.in_comment = GM_FALSE;
            *output = ' ';
            return GM_FALSE;
        }
        else
        {
            // 注释内容，直接跳过，不输出
            if(ch == '\n')
            {
                ppcs->line->end++;
            }
            *output = ' ';
            return GM_TRUE;
        }
    }
    else if((!ppcs->state.in_string && !ppcs->state.in_char))
    {
        if(ch == '/' && peek_char(ppcs->fb_read) == '/')
        {
            // 单行注释
            get_next_char(ppcs->fb_read);

            // 跳过直到行尾
            for(gm_char_t next = 0; 1; get_next_char(ppcs->fb_read))
            {
                next = peek_char(ppcs->fb_read);
                if (next == EOF || next == '\n' || next == '\r')
                {
                    break;
                }
            }
            *output = ' ';  // 注释替换为空格
            ppcs->state.in_comment = GM_FALSE;
            return GM_FALSE;
        }
        else if (ch == '/' && peek_char(ppcs->fb_read) == '*')
        {
            // 多行注释开始
            ppcs->state.in_comment = GM_TRUE;
            get_next_char(ppcs->fb_read);  // 消耗'*'
            *output = ' ';  // 用空格替换
            return GM_TRUE;
        }
    }

    return GM_FALSE;        // 不是注释
}

// 更新字符串/字符状态
GM_LOCAL gm_bool_t update_context_state(line_state_t *state, gm_char_t ch)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == state, GM_FALSE);

    if (!state->in_comment)
    {
        // 处理字符串状态
        if (ch == '"' && !state->in_char)
        {
            state->in_string = !state->in_string;
        }
        // 处理字符状态
        else if (ch == '\'' && !state->in_string)
        {
            state->in_char = !state->in_char;
        }
    }

    return GM_TRUE;
}

// 重置行的状态
GM_LOCAL gm_bool_t line_state_reset(line_state_t *state)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == state, GM_FALSE);

    GM_MEMSET((gm_void_t*)state, 0, sizeof(line_state_t));

    return GM_TRUE;
}

// 获取一个逻辑行
GM_LOCAL gm_bool_t ppcs_get_next_line(ppcs_context_t *ppcs)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    // 读完了
    if(ppcs->fb_read->reach_eof)
    {
        return GM_TRUE;
    }

    gm_char_t ch = 0;
    gm_char_t output_ch = 0;
    gm_bool_t is_comment = GM_FALSE;
    gm_bool_t is_continuation = GM_FALSE;
    gm_bool_t line_complete = GM_FALSE;
    gm_size_t line_buff_pos = 0;

    logic_line_reset(ppcs->line);
    line_state_reset(&ppcs->state);

    // 自动更新起始行号
    ppcs->line->start = ppcs->line->end + 1;

    while(!line_complete)
    {
        // 获取下一个字符
        ch = get_next_char(ppcs->fb_read);

        if(ch == EOF)
        {
            if (line_buff_pos == 0)
            {
                return GM_TRUE;  // 文件结束，没有数据
            }
            break;  // 文件结束，但还有数据
        }

        // 处理续行符
        is_continuation = handle_line_continuation(ppcs, ch);
        if(is_continuation)
        {
            continue;
        }

        // 处理注释
        output_ch = ch;
        is_comment = handle_comment(ppcs, ch, &output_ch);
        if(is_comment)
        {
            continue;
        }

        if(ch == '\r')
        {
            continue;       // '\r'不存储，避免多一行
        }

        // 记录行号
        if(ch == '\n')
        {
            ppcs->line->end++;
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
        update_context_state(&ppcs->state, ch);

        // 存储字符到行缓冲区，换行符不存储
        if (line_buff_pos < ppcs->line->capacity - 1)
        {
            if(output_ch != '\n')
            {
                ppcs->line->buff[line_buff_pos++] = output_ch;
            }
        }
        else
        {
            // 行缓冲区不足，动态扩展
            if(logic_line_buff_realloc(ppcs->line))
            {
                ppcs->line->buff[line_buff_pos++] = output_ch;
            }
            else
            {
                GM_DEBUG(PPCS_TAG, "logic_line_buff_realloc fail\n");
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
    while(line_buff_pos && ppcs->line->buff[line_buff_pos - 1] == ' ')
    {
        ppcs->line->buff[--line_buff_pos] = '\0';
    }

    // 确保行缓冲区以结束符结尾
    ppcs->line->buff[line_buff_pos] = 0;
    ppcs->line->size = line_buff_pos;

    return GM_TRUE;
}

// 进行预处理解析
GM_LOCAL gm_bool_t ppcs_parse(ppcs_context_t *ppcs)
{
    GM_LOCAL_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    file_read_buff_open(ppcs->fb_read);
    gm_file_buffer_open(ppcs->fb_write);
    
    gm_bool_t is_success = GM_FALSE;
    while(1)
    {
        // 获取当前行
        is_success = ppcs_get_next_line(ppcs);
        if(!is_success)
        {
            GM_DEBUG(PPCS_TAG, "ppcs_get_next_line fail\n");
            break;
        }

        // 处理当前行
        is_success = line_handler_run(ppcs->handler,
            ppcs->line, ppcs->fb_write);
        if(!is_success)
        {
            GM_DEBUG(PPCS_TAG, "ppcs_handle_current_line fail\n");
            break;
        }

        // 判断是否全部处理完
        if (ppcs->fb_read->reach_eof)
        {
            break;
        }
    }

    return is_success;
}

// 预处理开始入口
GM_PUBLIC gm_bool_t ppcs_start(ppcs_context_t *ppcs)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    GM_DEBUG(PPCS_TAG, "start\n");

    gm_bool_t is_success = GM_FALSE;
    is_success = ppcs_parse(ppcs);
    if(is_success)
    {
        GM_DEBUG(PPCS_TAG, "ppcs_parse success\n");
    }
    else
    {
        GM_DEBUG(PPCS_TAG, "ppcs_parse fail\n");
    }

    GM_DEBUG(PPCS_TAG, "finish!\n");

    return is_success;
}

// 预处理上下文初始化
GM_PUBLIC ppcs_context_t* ppcs_create(gm_char_t *input_name,
    gm_char_t *output_name, gm_size_t size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == input_name, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == output_name, GM_NULL);

    gm_bool_t is_ok = GM_FALSE;
    ppcs_context_t *ppcs = GM_NULL;

    do
    {
        ppcs = (ppcs_context_t*)GM_MALLOC(sizeof(ppcs_context_t));
        if(!ppcs)
        {
            GM_DEBUG(PPCS_TAG, "ppcs GM_MALLOC fail\n");
            break;
        }

        GM_MEMSET((gm_void_t*)ppcs, 0, sizeof(ppcs_context_t));

        // 创建文件读缓冲区
        ppcs->input_name = input_name;
        ppcs->fb_read = file_read_buff_create(input_name, FILE_BUFF_SIZE);
        if(GM_NULL == ppcs->fb_read)
        {
            GM_DEBUG(PPCS_TAG, "file_read_buff_create fail\n");
            break;
        }

        // 创建文件写缓冲区
        ppcs->output_name = output_name;
        ppcs->fb_write = gm_file_buffer_create(output_name,
            FILE_WRITE_ONLY, FILE_BUFF_SIZE);
        if(GM_NULL == ppcs->fb_write)
        {
            GM_DEBUG(PPCS_TAG, "gm_file_buffer_create fail\n");
            break;
        }

        // 创建逻辑行
        ppcs->line = logic_line_create(FILE_BUFF_SIZE);
        if(!ppcs->line)
        {
            GM_DEBUG(PPCS_TAG, "ppcs->line logical_line_create fail\n");
            break;
        }

        // 创建行处理器
        ppcs->handler = line_handler_create(REGION_SIZE);
        if(!ppcs->handler)
        {
            GM_DEBUG(PPCS_TAG, "ppcs->handler line_handler_create fail\n");
            break;
        }

        is_ok = GM_TRUE;
    }while(0);

    if(!is_ok)
    {
        ppcs_destroy(ppcs);
    }

    return ppcs;
}

// 预处理上下文销毁
GM_PUBLIC gm_bool_t ppcs_destroy(ppcs_context_t *ppcs)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == ppcs, GM_FALSE);

    if(ppcs->fb_read) file_read_buff_destroy(ppcs->fb_read);
    if(ppcs->fb_write) gm_file_buffer_destroy(ppcs->fb_write);
    if(ppcs->line) logic_line_destroy(ppcs->line);
    if(ppcs->handler) line_handler_destroy(ppcs->handler);
    GM_FREE(ppcs);

    return GM_TRUE;
}

