#ifndef __PREPROCESSOR_H__
#define __PREPROCESSOR_H__

#include "DropLang.h"
#include "gm_file.h"
#include "macro.h"
#include "directive.h"
#include "gm_string.h"


#define PPCS_TAG        "preprocessor"


typedef enum
{
    PPCS_TOKEN_ERROR,
    PPCS_TOKEN_UNFINISH,
    PPCS_TOKEN_SUCCESS,
    PPCS_TOKEN_EOF
} PPCS_TOKEN_E;


// 文件缓冲区
typedef struct file_read_buff
{
    FILE *handle;
    gm_char_t *name;
    gm_char_t *buff;
    gm_size_t pos;
    gm_size_t size;
    gm_size_t capacity;
    gm_bool_t reach_eof;
    gm_bool_t is_open;
} file_read_buff_t;

// 逻辑行
typedef struct logical_line
{
    gm_char_t *buff;
    gm_size_t pos;
    gm_size_t size;
    gm_size_t capacity;
    gm_size_t line_start;
    gm_size_t line_end;
} logical_line_t;


typedef struct line_state
{
    gm_bool_t in_char;
    gm_bool_t in_string;
    gm_bool_t in_comment;
    gm_bool_t in_continuation; // 在续行处理中
    gm_size_t line_number;
} line_state_t;


// 预处理上下文
typedef struct ppcs_context
{
    gm_char_t *input_name;
    gm_char_t *output_name;
    gm_region_t *ppcs_pool;

    gm_file_buffer_t *fb_write;
    file_read_buff_t *frb_read;
    logical_line_t *lp;
    line_state_t state;

    macro_t *macro_table;
    cond_compile_t *cond;

    gm_string_table_t *string_table;

} ppcs_context_t;


GM_PUBLIC ppcs_context_t* ppcs_init(gm_char_t *input_name,
    gm_char_t *output_name, gm_size_t size);

GM_PUBLIC gm_bool_t ppcs_start(gm_void_t);
GM_PUBLIC gm_bool_t ppcs_destroy(ppcs_context_t *ppcs);






#endif /* __PREPROCESSOR_H__ */