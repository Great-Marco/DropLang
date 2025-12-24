#ifndef __SYMBOL_TABLE_H__
#define __SYMBOL_TABLE_H__

#include "DropLang.h"
#include "gm_list.h"
#include "gm_region.h"

#define SYMBOL_TAG      "symbol"


// 符号种类
typedef enum
{
    // 后期可扩展自定义类型，typedef，struct这种
    SYMBOL_SCOPE,                   // 作用域
    SYMBOL_FUNC,                    // 函数
    SYMBOL_TMP_VAR,                 // 临时未确定的变量
    SYMBOL_GLOBAL_VAR,              // 全局变量
    SYMBOL_FUNC_ARG_VAR,            // 函数形参
    SYMBOL_FUNC_LOCAL_VAR           // 函数局部变量

} SYMBOL_TYPE_E;

typedef struct symbol_entry
{
    gm_char_t *name;
    gm_size_t size;
    SYMBOL_TYPE_E symbol_type;

    gm_void_t *data;

    gm_list_t list;
} symbol_entry;

typedef struct scope
{
    gm_bool_t is_valid;         // 是否生效
    gm_int32_t level;
    gm_size_t count;
    gm_char_t *scope_name;      // 作用域名称
    symbol_entry *symbol;
    struct scope *parent;
} scope;


typedef struct symbol_table
{
    scope *current;
    scope *global;
    // gm_string_table_t *string_pool;     // 整个文件的符号分配
    gm_region_t *pool;     // 分配内存池
} symbol_table_t;


/*************************** 符号表相关 ************************/
GM_PUBLIC symbol_table_t* symbol_table_init(gm_char_t *name, gm_size_t size);
GM_PUBLIC gm_bool_t symbol_table_destroy(symbol_table_t *t);

GM_PUBLIC scope* create_local_scope(scope *parent);
GM_PUBLIC scope* create_global_scope(gm_void_t);
GM_PUBLIC gm_bool_t exit_current_scope(scope *s);
GM_PUBLIC scope* enter_new_scope(scope *parent, gm_char_t *name);

GM_PUBLIC gm_bool_t check_is_redefinition(scope *s, gm_char_t *name);

GM_PUBLIC gm_bool_t scope_add_symbol_entry(scope *s, symbol_entry *entry);
GM_PUBLIC symbol_entry* scope_create_symbol_entry(scope* scope,
    gm_char_t *name, SYMBOL_TYPE_E type, gm_void_t *data, gm_size_t size);
GM_PUBLIC gm_bool_t symbol_table_collect_symbol(symbol_table_t *t,
    gm_char_t *name, SYMBOL_TYPE_E type, gm_void_t *data, gm_size_t size);


GM_PUBLIC symbol_entry* scope_alloc_symbol_entry(scope* scope);
GM_PUBLIC symbol_entry* scope_find_symbol(scope *s, gm_char_t *name);
GM_PUBLIC symbol_entry* current_scope_find_symbol(scope* s, gm_char_t *name);
GM_PUBLIC gm_size_t scope_get_symbol_size(symbol_entry *entry);


#endif /* __SYMBOL_TABLE_H__ */
