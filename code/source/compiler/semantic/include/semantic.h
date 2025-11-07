#ifndef __SEMANTIC_H__
#define __SEMANTIC_H__


#include "DropLang.h"
#include "gm_list.h"
#include "gm_region.h"
#include "parser.h"

#define SMTC_TAG        "semantic"
#define GLOBAL_SCOPE_NAME   "global scope"

typedef struct symbol_entry
{
    gm_char_t *name;
    gm_bool_t is_func;

    union symbol_entry_data
    {
        ast_var_decl_node *var;
        ast_func_decl_node *func;
    } data;

    gm_list_t list;
} symbol_entry;

typedef struct scope
{
    gm_int32_t level;
    gm_size_t count;
    gm_region_t *node_pool;     // 分配内存池
    gm_char_t *scope_name;      // 作用域名称
    symbol_entry *symbol;
    struct scope *parent;
} scope;


typedef struct symbol_table
{
    scope *current;
    scope *global;
    // gm_string_table_t *string_pool;     // 整个文件的符号分配
} symbol_table;

typedef struct semantic_context
{
    astnode *root;              // 抽象语法树根节点
    ast_visitor_t *visitor;     // 语义分析的访问者
    symbol_table *table;        // 符号表
    ast_type_node *current_return_type; // 专用于函数返回值类型判断
    gm_size_t error_count;
} semantic_context_t;


GM_PUBLIC symbol_table* symbol_table_init(gm_void_t);
GM_PUBLIC scope* create_local_scope(scope *parent);
GM_PUBLIC scope* create_global_scope(gm_void_t);
GM_PUBLIC gm_bool_t exit_current_scope(scope *s);
GM_PUBLIC scope* enter_new_scope(scope *s, gm_char_t *name);
GM_PUBLIC gm_bool_t check_redefinition(scope *s, gm_char_t *name);
GM_PUBLIC gm_bool_t scope_add_symbol(scope *s, symbol_entry *entry);
GM_PUBLIC symbol_entry* scope_alloc_symbol_entry(scope* scope);
GM_PUBLIC symbol_entry* scope_find_symbol(scope *s, gm_char_t *name);
GM_PUBLIC symbol_entry* current_scope_find_symbol(scope* s, gm_char_t *name);

GM_PUBLIC semantic_context_t* semantic_init(astnode *root);
GM_PUBLIC gm_bool_t semantic_analysis(semantic_context_t *context);
GM_PUBLIC gm_bool_t semantic_destroy(semantic_context_t *context);



#endif /* __SEMANTIC_H__ */