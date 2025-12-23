
#ifndef __MACRO_H__
#define __MACRO_H__

#include "DropLang.h"
#include "gm_hashtable.h"

#define MACRO_TAG           "macro"


typedef struct macro_node_t
{
    gm_char_t *value;           // 宏要替换的值
    gm_size_t value_len;
    gm_size_t line;             // 宏所在的行数
} macro_node_t;



typedef struct macro
{
    gm_hashtable_t *ht;
    gm_size_t count;
} macro_t;


GM_PUBLIC gm_bool_t macro_table_init(macro_t *macro);
GM_PUBLIC macro_t* macro_table_create(gm_void_t);
GM_PUBLIC gm_bool_t macro_table_deinit(macro_t *macro);
GM_PUBLIC gm_bool_t add_macro(macro_t *macro, gm_char_t *key, macro_node_t *value);
GM_PUBLIC gm_bool_t remove_macro(macro_t *macro, gm_char_t *key);

GM_PUBLIC gm_bool_t check_macro_is_redefine(macro_t *macro, gm_char_t *key);
GM_PUBLIC gm_bool_t get_macro_value(macro_t *macro, gm_char_t *key, macro_node_t **value);


#endif /* __MACRO_H__ */
