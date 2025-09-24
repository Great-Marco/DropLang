#include <stdio.h>
#include "preprocessor.h"
#include "gm_error.h"
#include "gm_string.h"
#include "gm_pool.h"
#include "lexer.h"
#include "parser.h"
#include "ir_gen.h"
#include "asm_gen.h"
#include "linker.h"

#define GM_TEST     1


#define debug(tag, format, ...)  \
    printf("%s [%s:%d] "format, tag, __FUNCTION__, __LINE__, ##__VA_ARGS__ );


// #define BUFF_SIZE   4*1024
#define BUFF_SIZE   50      // 缓冲区大小不能小于单个单词的最大长度
FileManager *pFile = GM_NULL;

int test(void)
{
    // gm_debug_string();
    // parser();
    // semantic();
    // lexer_run();
    parser();
    // ir_test();
    // asm_test();

    return 0;
}



int main(int argc, char *argv[])
{
    printf("Welcome to DropLang!\n");
#if GM_TEST
    test();

#else 
    // 1、预处理阶段
    // preprocessor();

    // 2、编译阶段


    // 2.1、词法分析

    gm_enum_t status = TOKEN_SUCCESS;
    char file_name [] = "E:/work/DropLang/code/test/unit_test/test_lexer.c";
    pFile = FileManager_Create(file_name , strlen(file_name), BUFF_SIZE);

    while(TOKEN_SUCCESS == status)
    {
        status = lexer(pFile);
    }

    FileManager_Destroy(pFile);

    
    // 2.2、语法分析
    parser();
#endif
    // 2.3、语义分析
    // semantic();

    // 3、链接阶段
    // linker();


    return 0;
}
