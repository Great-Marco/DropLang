#include <stdio.h>
#include "preprocessor.h"
#include "gm_error.h"
#include "gm_string.h"
#include "gm_pool.h"
#include "gm_stack.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "ir_gen.h"
#include "ir_opt.h"
#include "register_alloc.h"
#include "arch.h"
#include "asm_gen.h"
#include "linker.h"

#define GM_TEST     0


#define debug(format, ...)  \
    printf("[%s:%d] "format, __FUNCTION__, __LINE__, ##__VA_ARGS__ );


// #define BUFF_SIZE   4*1024
#define BUFF_SIZE   50      // 缓冲区大小不能小于单个单词的最大长度
FileManager *pFile = GM_NULL;

int test(void)
{
    gm_bool_t status = GM_FALSE;
    Parser *parser = GM_NULL;
    semantic_context_t *semantic = GM_NULL;
    ir_context_t *ir = GM_NULL;
    register_alloc_t *reg = GM_NULL;
    target_arch_config *target_arch = GM_NULL;
    asm_context_t *asm_context = GM_NULL;

    do
    {
        target_arch = target_arch_config_init(ARCH_X86);

        lexer_init();
        parser = parser_init();
        status = parser_analysis();
        if(GM_FALSE == status)
        {
            debug("parser_analysis fail\n");
            break;
        }

        semantic = semantic_init(parser->tree->root, parser->table);
        status = semantic_analysis();
        if(GM_FALSE == status)
        {
            debug("semantic_analysis fail\n");
            break;
        }

        // ir.txt 在输出结果目录
        ir = ir_init(parser->tree->root, "ir.txt");
        status = ir_generate();
        if(GM_FALSE == status)
        {
            debug("ir_code_gen fail\n");
            break;
        }

        reg = register_alloc_init(ir);
        status = register_alloc_start();
        if(GM_FALSE == status)
        {
            debug("register_alloc fail\n");
            break;
        }

        asm_context = asm_init(reg, target_arch, "output.s");
        status = asm_generate();
        if(GM_FALSE == status)
        {
            debug("asm_generate fail\n");
            break;
        }


    } while (0);
    
    if(asm_context)
    {
        asm_destroy(asm_context);
    }

    if(reg)
    {
        register_alloc_destroy(reg);
    }

    if(ir)
    {
        ir_destroy(ir);
    }

    if(semantic)
    {
        semantic_destroy(semantic);
    }
    if(parser)
    {
        parser_destroy(parser);
    }

    lexer_destroy();

    if(target_arch)
    {
        target_arch_config_destroy(target_arch);
    }

    return 0;
}



int main(int argc, char *argv[])
{
    printf("Welcome to DropLang!\n");
#if GM_TEST
    test();
#else
    
    ppcs_context_t * ppcs = GM_NULL;
    gm_bool_t status = GM_FALSE;
    char input_name [] = "E:/work/DropLang/code/test/unit_test/test_lexer.c";
    char output_name[] = "output.txt";
    ppcs = ppcs_init(input_name, output_name, 1024);
    if(GM_NULL == ppcs)
    {
        debug("ppcs_init fail\n");
        return -1;
    }

    status = ppcs_start();
    if(GM_FALSE == status)
    {
        debug("ppcs_start fail\n");
        return -1;
    }

    if(ppcs)
    {
        ppcs_destroy(ppcs);
    }

#endif

    return 0;
}
