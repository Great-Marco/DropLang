/************************************************************
 * 文件名称: gm_file.c
 * 文件功能: 逻辑行的具体实现
 * 
 * 【实现概述】
 * 1. 同时申请一个字符数组作为缓冲区，提供一个外部操作接口进行写入，
 * 写入的结果先存放在缓冲区，缓冲区满后，才进行系统调用写入文件
 * 
 * 【核心算法】
 * 1. 看对应的函数注释
 * 
 * 【性能考虑】
 * 1. 缓冲区的大小可以根据需要来设置
 * 2. 对于写入较大的字符串时，直接写入文件，不使用缓冲区
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


#include "gm_file.h"

// 创建文件缓冲区
GM_PUBLIC gm_file_buffer_t* gm_file_buffer_create(
    gm_char_t *file_name, gm_char_t *file_mode, gm_size_t buff_size)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == file_name, GM_NULL);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == file_mode, GM_NULL);

    gm_file_buffer_t *fb = GM_NULL;
    fb = (gm_file_buffer_t*)GM_MALLOC(sizeof(gm_file_buffer_t));
    if(GM_NULL == fb)
    {
        GM_DEBUG(UTILS_TAG, "f GM_MALLOC fail\n");
        return fb;
    }

    GM_MEMSET((gm_void_t*)fb, 0, sizeof(gm_file_buffer_t));

    // 申请缓冲区
    fb->buffer = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t)*buff_size);
    if(GM_NULL == fb->buffer)
    {
        GM_DEBUG(UTILS_TAG, "f->buffer GM_MALLOC fail\n");
        GM_FREE(fb);
        return GM_NULL;
    }

    // 复制文件名
    fb->file_name = GM_STRDUP(file_name);
    if(GM_NULL == fb->file_name)
    {
        GM_DEBUG(UTILS_TAG, "f->file_name GM_STRDUP fail\n");
        GM_FREE(fb->buffer);
        GM_FREE(fb);
        return GM_NULL;
    }

    // 复制访问模式
    fb->file_mode = GM_STRDUP(file_mode);
    if(GM_NULL == fb->file_name)
    {
        GM_DEBUG(UTILS_TAG, "f->file_name GM_STRDUP fail\n");
        GM_FREE(fb->buffer);
        GM_FREE(fb->file_name);
        GM_FREE(fb);
        return GM_NULL;
    }

    fb->capacity = buff_size;

    return fb;
}

// 销毁文件缓冲区
GM_PUBLIC gm_bool_t gm_file_buffer_destroy(gm_file_buffer_t *fb)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    gm_file_buffer_close(fb);

    GM_FREE(fb->file_mode);
    GM_FREE(fb->file_name);
    GM_FREE(fb->buffer);
    GM_FREE(fb);
    fb = GM_NULL;

    return GM_TRUE;
}

// 打开文件缓冲区
GM_PUBLIC gm_bool_t gm_file_buffer_open(gm_file_buffer_t *fb)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    // 不需要重复打开
    if(fb->is_open)
    {
        return GM_TRUE;
    }

    fb->file_handle = fopen(fb->file_name, fb->file_mode);
    if(GM_NULL == fb->file_handle)
    {
        GM_DEBUG(UTILS_TAG, "fb->file_handle fopen fail\n");
        return GM_FALSE;
    }

    fb->position = 0;
    fb->is_open = GM_TRUE;

    return GM_TRUE;
}

// 关闭文件缓冲区
GM_PUBLIC gm_bool_t gm_file_buffer_close(gm_file_buffer_t *fb)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    if(GM_FALSE == fb->is_open)
    {
        return GM_TRUE;
    }

    // 先刷新缓冲区
    gm_file_buffer_fflush(fb);

    fclose(fb->file_handle);

    return GM_TRUE;
}

// 刷新文件缓冲区
GM_PUBLIC gm_bool_t gm_file_buffer_fflush(gm_file_buffer_t *fb)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);
    gm_size_t write_bytes = 0;

    if(GM_FALSE == fb->is_open)
    {
        return GM_FALSE;
    }

    // 最好是有写操作的访问模式调用，读模式不应该调用

    if(fb->position > 0)
    {
        write_bytes = fwrite(fb->buffer,
            sizeof(gm_char_t), fb->position, fb->file_handle);
        if(write_bytes != fb->position)
        {
            GM_DEBUG(UTILS_TAG, "fwrite fail, write_byte = %d\n", write_bytes);
            return GM_FALSE;
        }
    }

    fflush(fb->file_handle);
    fb->position = 0;

    return GM_TRUE;
}

// 格式化写入文件缓冲区 (核心函数)
GM_PUBLIC gm_bool_t gm_file_buffer_write(gm_file_buffer_t *fb,
    GM_CONST gm_char_t *format, ...)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    if(GM_FALSE == fb->is_open)
    {
        return GM_FALSE;
    }

    va_list args = GM_NULL;
    gm_size_t remain = 0;
    gm_int32_t write_bytes = 0;
    gm_bool_t status = GM_FALSE;

    // 计算剩余缓冲区空间
    remain = fb->capacity - fb->position;

    // 如果缓冲区空间不足预留的安全边界，需先刷新
    if (remain < 128)
    {
        status = gm_file_buffer_fflush(fb);
        if(GM_FALSE == status)
        {
            return GM_FALSE;
        }

        remain = fb->capacity;
    }

    va_start(args, format);
    // 安全的计算格式后需要写入的数据长度
    write_bytes = vsnprintf(fb->buffer + fb->position, remain ,format, args);
    va_end(args);

    if(write_bytes < 0)
    {
        GM_DEBUG(UTILS_TAG, "vsnprintf fail\n");
        return GM_FALSE;
    }

    // 如果格式化后的内容超过了剩余空间
    if((gm_size_t)write_bytes >= remain)
    {
        // 先刷新缓冲区
        status = gm_file_buffer_fflush(fb);
        if(GM_FALSE == status)
        {
            return GM_FALSE;
        }

        // 如果单个内容超过缓冲区大小，需要特殊处理
        if(write_bytes >= fb->capacity)
        {
            // 直接写入文件（不经过缓冲区）
            va_start(args, format);
            vfprintf(fb->file_handle, format, args);
            va_end(args);
            fflush(fb->file_handle);
        }
        // 否则重新尝试写入到空缓冲区
        else
        {
            va_start(args, format);
            write_bytes = vsnprintf(fb->buffer, fb->capacity, format, args);
            va_end(args);
            if (write_bytes > 0)
            {
                fb->position = write_bytes;
            }
        }
    }
    else
    {
        fb->position += write_bytes;
    }

    return GM_FALSE;
}

// 字符串写入文件缓冲区
GM_PUBLIC gm_bool_t gm_file_buffer_write_string(
    gm_file_buffer_t *fb, GM_CONST gm_char_t *string, gm_size_t len)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(GM_NULL == string, GM_FALSE);
    GM_PUBLIC_PARAM_CHECK(0 == len, GM_TRUE);

    gm_size_t remain = 0;
    gm_bool_t status = GM_FALSE;

    if(GM_FALSE == fb->is_open)
    {
        return GM_FALSE;
    }

    // 如果字符串长度太长，则直接格式化写入文件
    if(len > 1024)
    {
        return gm_file_buffer_write(fb, "%s", string);
    }

    // 计算缓冲区剩余空间
    remain = fb->capacity - fb->position;

    // 如果空间不够则需要刷新缓冲区
    if(len >= remain)
    {
        status = gm_file_buffer_fflush(fb);
        if(GM_FALSE == status)
        {
            return GM_FALSE;
        }

        remain = fb->capacity;
    }

    // 如果字符串长度仍然超过缓冲区大小
    // 说明缓冲区本来就小于字符串大小，直接写文件
    if(len >= remain)
    {
        fwrite(string, sizeof(gm_char_t), len, fb->file_handle);
        fflush(fb->file_handle);
    }
    // 否则复制到缓冲区
    else
    {
        GM_MEMCPY(fb->buffer+fb->position, string, len);
        fb->position += len;
    }

    return GM_TRUE;
}


// 从文件缓冲区读(未完善)
GM_PUBLIC gm_bool_t gm_file_buffer_read(gm_file_buffer_t *fb)
{
    GM_PUBLIC_PARAM_CHECK(GM_NULL == fb, GM_FALSE);

    gm_size_t read_bytes = 0;

    if(GM_FALSE == fb->is_open)
    {
        return GM_FALSE;
    }

    if(fb->is_eof)
    {
        return GM_TRUE;
    }

    // 先清空缓冲区
    GM_MEMSET((gm_void_t*)fb->buffer, 0, sizeof(gm_char_t) * fb->capacity);

    read_bytes = fread(fb->buffer,
        sizeof(gm_char_t), fb->capacity, fb->file_handle);

    // 读到末尾了
    if(read_bytes < fb->capacity && feof(fb->file_handle))
    {
        fb->is_eof = GM_TRUE;
    }

    return GM_TRUE;
}
