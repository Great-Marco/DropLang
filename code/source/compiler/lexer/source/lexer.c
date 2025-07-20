

// 词法分析器整体是一个状态机,不采用之前的一个大状态转换矩阵的方式实现，存储太多无用的
// 东西,而是采用一种大表跳小表的方式，比较常见


#include "lexer.h"


#define BUFF_SIZE   4*1024
GM_LOCAL gm_char_t g_source_buff[BUFF_SIZE] = {0};
GM_LOCAL gm_size_t g_source_ptr_offset = 0;


// 处理标识符
GM_LOCAL gm_bool_t handle_Identify()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理关键字
GM_LOCAL gm_bool_t handle_KeyWord() 
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}


// 处理变量或者函数名
GM_LOCAL gm_bool_t handle_Variable()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理字符串常量
GM_LOCAL gm_bool_t handle_String()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理数字常量
GM_LOCAL gm_bool_t handle_Number()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理运算符
GM_LOCAL gm_bool_t handle_Operator()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 处理分隔符
GM_LOCAL gm_bool_t handle_Separator()
{
    gm_bool_t ret_value = GM_FALSE;

    return ret_value;
}

// 获取源码字符
GM_PUBLIC gm_bool_t getSource(gm_char_t *buff, gm_size_t size, gm_size_t offset)
{
    // 打开文件

    // 偏移 offset

    // 先清空 buff
    GM_MEMSET((void*)buff, 0, BUFF_SIZE);

    // 读取 size 个字节到buff，预处理已经解决中文半字问题，全部都是单个字符

    // 关闭文件

}



// 词法分析器过程
GM_PUBLIC gm_bool_t lexer(void)
{

    gm_bool_t status = GM_TRUE;
    gm_char_t *buff = g_source_buff;
    
    GM_LOCAL gm_index_t i = 0;
    gm_size_t i_start = i;
#if 0
    // 第一次读取源文件
    if(i == 0)
    {
        getSource(buff, BUFF_SIZE, g_source_ptr_offset);
    }

    for(;status;)
    {
        // buff读完了，再从源文件中读取一个
        if(i == BUFF_SIZE)
        {
            i = 0;
            i_start = i;
            
            getSource(buff, BUFF_SIZE, g_source_ptr_offset);
        }

        for(; i < BUFF_SIZE; i++)
        {
            // 状态转换

            // 识别数字前缀
            if(buff[i] >= '0' && buff[i] <= '9')
            {
                status = handle_Number();
                if(GM_TRUE == status)
                {
                    // token收入一个数字

                }
                break;
            }
        }

        // 计算偏移量
        g_source_ptr_offset += (i - i_start);
    }

    // 词法分析有错误，停止分析，打印错误信息
    if(GM_FALSE == status)
    {

    }
#endif

    return status;
}