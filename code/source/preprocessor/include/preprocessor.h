#ifndef __PREPROCESSOR_H__
#define __PREPROCESSOR_H__

#include "DropLang.h"
#include "gm_file.h"
#include "directive.h"



#define PPCS_TAG        "preprocessor"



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



typedef struct line_state
{
    gm_bool_t in_char;
    gm_bool_t in_string;
    gm_bool_t in_comment;
    gm_bool_t in_continuation; // 在续行处理中
} line_state_t;


// 预处理上下文
typedef struct ppcs_context
{
    gm_char_t *input_name;
    gm_char_t *output_name;

    gm_file_buffer_t *fb_write;
    file_read_buff_t *fb_read;

    logic_line_t *line;
    line_state_t state;

    line_handler_t *handler;

} ppcs_context_t;


GM_PUBLIC ppcs_context_t* ppcs_create(gm_char_t *input_name,
    gm_char_t *output_name, gm_size_t size);

GM_PUBLIC gm_bool_t ppcs_start(ppcs_context_t *ppcs);
GM_PUBLIC gm_bool_t ppcs_destroy(ppcs_context_t *ppcs);






#endif /* __PREPROCESSOR_H__ */