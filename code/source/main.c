/**********************************************************
 * 文件名称: main.c
 * 文件功能: DropLang的程序入口
 * 
 * 【实现概述】
 * 1. 略
 * 
 * 【核心算法】
 * 1. 略
 * 
 * 【性能考虑】
 * 1. 略
 * 
 * 创建作者: Great Macro
 * 定版日期: 2025年12月28日
 * 版本: v1.0
 ***********************************************************/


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

int start_compile(char *input_name, char *ppcs_name, char *ir_name)
{
    gm_bool_t is_success = GM_FALSE;
    ppcs_context_t *ppcs = GM_NULL;
    parser_t *parser = GM_NULL;
    semantic_context_t *semantic = GM_NULL;
    ir_context_t *ir = GM_NULL;
    register_alloc_t *reg = GM_NULL;
    target_arch_config *target_arch = GM_NULL;
    asm_context_t *asm_context = GM_NULL;

    do
    {
        ppcs = ppcs_create(input_name, ppcs_name, 1024);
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

        is_success = lexer_init(ppcs_name, BUFF_SIZE);
        if(!is_success)
        {
            debug("lexer_init fail\n");
            break;
        }

        parser = parser_create(ppcs_name);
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
        ir = ir_create(parser->tree->root, ir_name);
        is_success = ir_generate(ir);
        if(!is_success)
        {
            debug("ir_code_gen fail\n");
            break;
        }

        reg = register_alloc_create(ir);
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

    return is_success;
}

int test(void)
{
    char input_name [] = "E:/work/DropLang/code/test/unit_test/test_lexer.c";
    char ppcs_name[] = "output.i";
    char ir_name[] = "output.txt";

    return start_compile(input_name, ppcs_name, ir_name);
}

char* get_ppcs_name(char *input)
{
    if(!input)
    {
        debug("params is null\n");
        return -1;
    }

    int i = 0;
    for(i = 0; input[i]; i++)
    {
        if(input[i] == '.')
        {
            break;
        }
    }

    char *ppcs = malloc(sizeof(char)*(i+3));
    if(!ppcs)
    {
        debug("ppcs malloc fail\n");
        return -1;
    }
    memcpy(ppcs, input, i+1);
    ppcs[i+1] = 'i';
    ppcs[i+2] = 0;

    return ppcs;
}

char* get_ir_name(char *input)
{
    if(!input)
    {
        debug("params is null\n");
        return -1;
    }

    int i = 0;
    for(i = 0; input[i]; i++)
    {
        if(input[i] == '.')
        {
            break;
        }
    }

    char *ir = malloc(sizeof(char)*(i+5));
    if(!ir)
    {
        debug("ppcs malloc fail\n");
        return -1;
    }
    memcpy(ir, input, i+1);
    ir[i+1] = 't';
    ir[i+2] = 'x';
    ir[i+3] = 't';
    ir[i+4] = 0;

    return ir;
}


int droplang_run(char *input_name)
{
    if(!input_name)
    {
        debug("error: input_name is null\n");
        return -1;
    }

    char *ppcs_output_name = get_ppcs_name(input_name);
    char *ir_output_name = get_ir_name(input_name);

    int is_success = 0;
    is_success = start_compile(input_name,
        ppcs_output_name, ir_output_name);
    
    if(is_success)
    {
        printf("\n******************************************\n");
        printf("compile success!\n");
        printf("preprocessor result is in file: %s\n", ppcs_output_name);
        printf("ir result is in file: %s\n", ir_output_name);
    }
    else
    {
        printf("compile fail\n");
    }

    if(ppcs_output_name) free(ppcs_output_name);
    if(ir_output_name) free(ir_output_name);
    return 0;
}


int main(int argc, char *argv[])
{
    printf("\n*****************Welcome to DropLang V1.0!***********************\n");
#if GM_TEST
    test();
#else
    if(argc < 1)
    {
        printf("please input source file name, like droplang xxx\n");
        return 0;
    }

    char *file_name = argv[1];
    droplang_run(file_name);
#endif

    return 0;
}
