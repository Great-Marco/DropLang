#include <stdio.h>
#include "preprocessor.h"
#include "gm_error.h"
#include "gm_string.h"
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

#define GM_TEST     1


#define debug(format, ...)  \
    printf("[%s:%d] "format, __FUNCTION__, __LINE__, ##__VA_ARGS__ );


#define BUFF_SIZE   4*1024
// #define BUFF_SIZE   50      // 缓冲区大小不能小于单个单词的最大长度

int test(void)
{
    gm_bool_t is_success = GM_FALSE;
    ppcs_context_t *ppcs = GM_NULL;
    parser_t *parser = GM_NULL;
    semantic_context_t *semantic = GM_NULL;
    ir_context_t *ir = GM_NULL;
    register_alloc_t *reg = GM_NULL;
    target_arch_config *target_arch = GM_NULL;
    asm_context_t *asm_context = GM_NULL;

    char input_name [] = "E:/work/DropLang/code/test/unit_test/test_lexer.c";
    char output_name[] = "output.i";

    do
    {
        ppcs = ppcs_create(input_name, output_name, 1024);
        if(!ppcs)
        {
            debug("ppcs_create fail\n");
            break;
        }

        is_success = ppcs_start(ppcs);
        if(!is_success)
        {
            debug("ppcs_start fail\n");
            ppcs_destroy(ppcs);
            break;
        }

        if(ppcs) ppcs_destroy(ppcs);

        target_arch = target_arch_config_init(ARCH_X86);

        is_success = lexer_init(output_name, BUFF_SIZE);
        if(!is_success)
        {
            debug("lexer_init fail\n");
            break;
        }

        parser = parser_create(output_name);
        is_success = parser_analysis(parser);
        if(!is_success)
        {
            debug("parser_analysis fail\n");
            break;
        }

        semantic = semantic_create(parser->tree->root, parser->table);
        is_success = semantic_analysis(semantic);
        if(!is_success)
        {
            debug("semantic_analysis fail\n");
            break;
        }

        // ir.txt 在输出结果目录
        ir = ir_init(parser->tree->root, "ir.txt");
        is_success = ir_generate(ir);
        if(!is_success)
        {
            debug("ir_code_gen fail\n");
            break;
        }

        reg = register_alloc_init(ir);
        is_success = register_alloc_start(reg);
        if(!is_success)
        {
            debug("register_alloc fail\n");
            break;
        }

        // asm_context = asm_init(reg, target_arch, "output.s");
        // is_success = asm_generate();
        // if(!is_success)
        // {
        //     debug("asm_generate fail\n");
        //     break;
        // }


    } while (0);
    
    // if(asm_context) asm_destroy(asm_context);

    if(reg) register_alloc_destroy(reg);

    if(ir) ir_destroy(ir);

    if(semantic) semantic_destroy(semantic);

    if(parser) parser_destroy(parser);

    lexer_destroy();

    if(target_arch) target_arch_config_destroy(target_arch);

    return 0;
}



int main(int argc, char *argv[])
{
    printf("Welcome to DropLang!\n");
#if GM_TEST
    test();
#else


#endif

    return 0;
}
