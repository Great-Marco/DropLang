


#ifndef __LOGIC_LINE_H__
#define __LOGIC_LINE_H__

#include "DropLang.h"

#define LINE_TAG           "LOGIC_LINE"


// 逻辑行
typedef struct logic_line
{
    gm_char_t *buff;
    gm_size_t pos;
    gm_size_t size;
    gm_size_t capacity;
    gm_size_t start;
    gm_size_t end;
} logic_line_t;


GM_PUBLIC gm_bool_t logic_line_reset(logic_line_t *line);
GM_PUBLIC gm_bool_t logic_line_buff_realloc(logic_line_t *line);
GM_PUBLIC logic_line_t* logic_line_create(gm_size_t capacity);
GM_PUBLIC gm_bool_t logic_line_destroy(logic_line_t *line);

#endif /* __LOGIC_LINE_H__ */
