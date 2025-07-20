
// 执行整个预处理过程

#include <stdio.h>

#include "preprocessor.h"



/* 预处理场景如下：
1、常规写法，规范顶格写
2、






*/





// int get_token(gm_char_t *str, gm_len_t str_len)
// {
//     gm_char_t *p_str = GM_NULL;
//     gm_index_t i = 0;
    
//     GM_PARAM_CHECK(str == NULL, 0);

//     p_str = str;

//     for(i = 0; i < str_len; i++)
//     {   
        
//         // 1、跳过多余的空格和换行，获取到第一个有效字符
//         for(; (str[i] == " " || str[i] == '\n') && i < str_len; i++);

//         // 2、跳过注释,一整行直接跳过
//         if(i < str_len && str[i++] == '/')
//         {
//             // 跳过注释 "//"
//             if(i < str_len && str[i++] == '/')
//             {
//                 // 移动到本行最后一个字符
//                 for(; str[i] != '\n' && i < str_len; i++);
//                 continue; // 返回
//             }

//             // 跳过注释 "/* */"
//             else if(i < str_len && str[i++] == '/')
//             {

//             }
//         }
//     }


// }


// 预处理主程序
int preprocessor(void)
{
    GM_DEBUG(PPCS_TAG, "start\n");
    GM_DEBUG(PPCS_TAG, "finish\n");
    return 1;
}