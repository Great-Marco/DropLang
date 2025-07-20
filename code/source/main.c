#include <stdio.h>
#include "preprocessor.h"
#include "lexer.h"
#include "parser.h"
#include "linker.h"


#define debug(tag, format, ...)  \
    printf("%s [%s:%d] "format, tag, __FUNCTION__, __LINE__, ##__VA_ARGS__ );




int main(int argc, char *argv[])
{
    printf("Welcome to DropLang!\n");

    // 1、预处理阶段
    preprocessor();

    // 2、编译阶段


    // 2.1、词法分析
    lexer();

    // 2.2、语法分析
    parser();
    

    // 2.3、语义分析
    semantic();

    // 3、链接阶段
    linker();


    return 0;
}