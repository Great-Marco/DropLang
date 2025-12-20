
#ifndef __DIRECTIVE_H__
#define __DIRECTIVE_H__

#include "DropLang.h"
#include "gm_region.h"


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


typedef struct dir_keyword
{
    DIR_TYPE_E type;
    gm_char_t *keyword;
} dir_keyword_t;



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


typedef struct cond_compile_node
{
    COND_COMPILE_E type;
    gm_size_t line;
    gm_bool_t is_active;
    gm_bool_t seen_true;
    gm_bool_t in_else_branch;
    struct cond_compile_node *prev;
} cond_compile_node;


typedef struct cond_compile
{
    cond_compile_node *top;       // 可考虑采用通用栈，注意内存消耗
    gm_region_t *pool;
    gm_size_t depth;
} cond_compile_t;


GM_PUBLIC cond_compile_t* cond_compile_create(gm_size_t size);
GM_PUBLIC gm_bool_t cond_compile_destroy(cond_compile_t *cc);
GM_PUBLIC gm_bool_t cond_compile_is_acitve(cond_compile_t *cc);


GM_PUBLIC DIR_TYPE_E check_directive_keyword(gm_char_t *str, gm_size_t len);

GM_PUBLIC cond_compile_node* cond_compile_get_top(cond_compile_t *cc);
GM_PUBLIC gm_bool_t cond_compile_stack_isempty(cond_compile_t *cc);
GM_PUBLIC gm_bool_t cond_compile_stack_is_active(cond_compile_t *cc);

GM_PUBLIC gm_bool_t cond_compile_current_is_active(cond_compile_t *cc);
GM_PUBLIC gm_bool_t cond_compile_pop_node(cond_compile_t *cc);
GM_PUBLIC gm_bool_t cond_compile_push_node(cond_compile_t *cc,
    COND_COMPILE_E type, gm_size_t line, gm_bool_t is_active,
    gm_bool_t seen_true, gm_bool_t in_else_branch);

#endif /* __DIRECTIVE_H__ */
