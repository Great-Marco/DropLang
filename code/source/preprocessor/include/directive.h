
#ifndef __DIRECTIVE_H__
#define __DIRECTIVE_H__

#include "DropLang.h"
#include "gm_file.h"
#include "gm_region.h"
#include "macro.h"
#include "logic_line.h"

#define DIR_TAG         "directive"

typedef enum
{
    DIR_NONE = -1,
    // 宏定义
    DIR_DEFINE = 0,
    DIR_UNDEF,

    // 条件编译
    DIR_IF,
    DIR_ELIF,
    DIR_ELSE,
    DIR_IFDEF,
    DIR_IFNDEF,
    DIR_ENDIF,

    // include
    DIR_INCLUDE,
    DIR_MAX
} DIR_TYPE_E;



// 条件编译指令类型
typedef enum
{
    COND_IF,
    COND_ELIF,
    COND_ELSE,
    COND_IFDEF,
    COND_IFNDEF,
    COND_ENDIF,
} COND_COMPILE_E;



typedef struct cond_compile_node_t
{
    COND_COMPILE_E type;
    gm_size_t line;
    gm_bool_t is_active;
    gm_bool_t seen_true;
    gm_bool_t in_else_branch;
    struct cond_compile_node_t *prev;
} cond_compile_node_t;


typedef struct cond_compile
{
    cond_compile_node_t *top;
    gm_size_t depth;
} cond_compile_t;


typedef struct line_handler
{
    gm_region_t *pool;
    macro_t macro_table;
    cond_compile_t cc;
} line_handler_t;

typedef (*handle_func_t)(line_handler_t* handler, logic_line_t* line);

typedef struct dir_keyword
{
    DIR_TYPE_E type;
    gm_char_t* keyword;
    handle_func_t func;
} dir_keyword_t;


GM_PUBLIC line_handler_t* line_handler_create(gm_size_t pool_size);
GM_PUBLIC gm_bool_t line_handler_destroy(line_handler_t* handler);
GM_PUBLIC gm_bool_t line_handler_run(line_handler_t *handler,
    logic_line_t *line, gm_file_buffer_t *fb_write);


#endif /* __DIRECTIVE_H__ */
