

#include "semantic.h"
#include "gm_string.h"

#if 0
// 语义分析：类型检查、声明检查、函数检查、控制流检查



// ast节点类型
typedef enum
{
    NODE_PROGRAME,          // 主程序，main
    NODE_VAR_DECL,          // 变量声明
    NODE_VAR_DEF,           // 变量定义
    NODE_VAR_REF,           // 变量引用

    NODE_FUNC_DECL,         // 函数声明
    NODE_FUNC_DEF,          // 函数定义
    NODE_FUNC_REF,          // 函数调用

    NODE_ASSIGN,            // 赋值语句

    NODE_INT_CONST,         // int常量
    NODE_CHAR_CONST,        // char常量
    NODE_DOUBLE_CONST,      // double常量

} ASTNodeType;

// 基本数据类型
typedef enum
{
    TYPE_INT,               // int
    TYPE_CHAR,              // char
    TYPE_DOUBLE,            // double

    TYPE_UNKNOWN,
} DataType;


// 符号表
typedef struct symboltable
{
    gm_char_t *name;
    DataType type;

    gm_bool_t is_function;

    struct symboltable*next;

} SymbolTable;


#define BLOCK_BIT       3
#define BLOCK_SIZE      (1 << BLOCK_BIT)

typedef struct astnode      ASTNode;

typedef struct child_block
{
    ASTNode *child[BLOCK_SIZE];
    struct child_block *next;
} ChildBlock;

typedef struct astnode
{
    ASTNodeType node_type;          // 节点类型
    DataType data_type;             // 节点的数据类型

    gm_char_t *name;                // 标识符，函数名称

    union data
    {
        gm_char_t char_value;
        gm_int32_t int_value;
        double double_value;
        gm_char_t* string_value;
    };


    struct astnode *parent;         // 父节点
    ChildBlock *first_block;        // 第一个块
    ChildBlock *last_block;         // 最新一个块
    gm_size_t child_count;          // 节点数量

    SymbolTable *symbol;

} ASTNode;

// 创建ast节点
GM_LOCAL ASTNode* create_astnode(ASTNodeType node_type, DataType data_type, gm_char_t *name, gm_char_t* data)
{
    ASTNode *n = (ASTNode*)GM_MALLOC(sizeof(ASTNode));
    if(GM_NULL == n)
    {
        GM_DEBUG(SMTC_TAG, "n GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)n, 0, sizeof(ASTNode));
    n->node_type = node_type;
    n->name = name;
    n->data = *data;

    return n;
}

// 添加子节点
GM_LOCAL gm_bool_t add_child(ASTNode *parent, ASTNode *child)
{
    GM_PARAM_CHECK(GM_NULL == parent, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == child, GM_FALSE);

    ChildBlock *p = GM_NULL;

    if(GM_NULL == parent->first_block)
    {
        p = (ChildBlock*)GM_MALLOC(sizeof(ChildBlock));
        if(GM_NULL == p)
        {
            GM_DEBUG(SMTC_TAG, "p GM_MALLOC fail\n");
            return GM_FALSE;
        }
        GM_MEMSET((gm_void_t*)p, 0, sizeof(ChildBlock));

        parent->first_block = p;
        parent->last_block = parent->first_block;
    }

    gm_index_t index = parent->child_count;
    gm_index_t block_index = index >> BLOCK_BIT;
    gm_index_t slot_index = index & (BLOCK_SIZE - 1);

    // 添加新的块
    if(slot_index == 0 && block_index > 0)
    {
        p = (ChildBlock*)GM_MALLOC(sizeof(ChildBlock));
        if(GM_NULL == p)
        {
            GM_DEBUG(SMTC_TAG, "p GM_MALLOC fail\n");
            return GM_FALSE;
        }
        GM_MEMSET((gm_void_t*)p, 0, sizeof(ChildBlock));

        parent->last_block->next = p;
        parent->last_block = p;
    }

    parent->last_block->child[last_block] = child;
    parent->child_count++;

    return GM_TRUE;
}


// 获取子节点
ASTNode* get_child(ASTNode *parent, gm_index_t index)
{
    GM_PARAM_CHECK(GM_NULL == parent, GM_NULL);


    return GM_NULL;
}


// 从符号表中查找
GM_LOCAL SymbolTable* find_in_symbol_table(SymbolTable *t, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == t, GM_NULL);


    for(SymbolTable *p = t->next; p; p = p->next)
    {
        if(GM_STRCMP(p->name, name) == 0)
        {
            return p;
        }
    }

    return GM_NULL;
}


// 添加到符号表
GM_LOCAL gm_bool_t add_in_symbol_table(SymbolTable *t, SymbolTable *n)
{
    GM_PARAM_CHECK(GM_NULL == t, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == n, GM_FALSE);


    n->next = t->next;
    t->next = n;


    return GM_TRUE;
}


// 语义分析
GM_LOCAL gm_bool_t semantic_analysis()
{
    gm_bool_t ret = GM_FALSE;


    return ret;
}



// 初始化AST树
GM_LOCAL ASTNode* ast_tree_init(void)
{
    ASTNode *root = create_astnode();



    return root;
}

#else
// 作用域符号表操作, 没有考虑内存泄漏

// 符号表条目
typedef struct symbol_entry
{
    gm_int32_t scope_level; // 倒推作用域
    gm_char_t *name;
    struct symbol_entry *next;
} SymbolEntry;


// 作用域
typedef struct scope
{
    gm_int32_t level;       // 当前的作用域层次
    gm_size_t count;        // 符号的数量

    struct scope* parent;   // 上级作用域
    SymbolEntry *symbol;    // 符号表
} Scope;


// 符号表结构
typedef struct symbol_table
{
    Scope* current_scope;       // 当前作用域
    Scope* global_scope;    // 全局作用域
} SymbolTable;


// 创建一个符号表条目
SymbolEntry* create_symbol_entry(gm_char_t *name, gm_int32_t scope_level)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);

    SymbolEntry *p = GM_NULL;
    p = (SymbolEntry*)GM_MALLOC(sizeof(SymbolEntry));
    if(GM_NULL == p)
    {
        GM_DEBUG(SMTC_TAG, "p GM_MALLOC\n");
        return p;
    }

    gm_size_t len = GM_STRLEN(name);
    p->name = (gm_char_t*)GM_MALLOC(sizeof(gm_char_t) * (len + 1));
    if(GM_NULL == p->name)
    {
        GM_DEBUG(SMTC_TAG, "p->name GM_MALLOC fail\n");
        GM_FREE(p);
        return GM_NULL;
    }

    GM_MEMCPY((gm_void_t*)p->name, name, len);
    p->name[len] = '\0';

    p->next = GM_NULL;
    p->scope_level = scope_level;

    return p;
}

// 初始化全局作用域
Scope* create_global_scope(gm_void_t)
{
    Scope *p = (Scope*)GM_MALLOC(sizeof(Scope));
    if(GM_NULL == p)
    {
        GM_DEBUG(SMTC_TAG, "p GM_MALLOC fail\n");
        return GM_NULL;
    }

    p->level = 0;
    p->parent = GM_NULL;
    p->count = 0;
    p->symbol = create_symbol_entry("?", 0);

    return p;
}

// 创建新的作用域
Scope* create_scope(Scope *parent)
{
    GM_PARAM_CHECK(GM_NULL == parent, GM_NULL);

    Scope *p = (Scope*)GM_MALLOC(sizeof(Scope));
    if(GM_NULL == p)
    {
        GM_DEBUG(SMTC_TAG, "p GM_MALLOC fail\n");
        return GM_NULL;
    }

    p->level = parent->level + 1;
    p->parent = parent;
    p->count = 0;
    p->symbol = create_symbol_entry("?", p->level);
    
    return p;
}


// 进入新的作用域
gm_bool_t enter_new_scope(SymbolTable *table)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_FALSE);

    Scope *new_scope = create_scope(table->current_scope);
    if(GM_NULL == new_scope)
    {
        GM_DEBUG(SMTC_TAG, "new_scope GM_MALLOC fail\n");
        return GM_FALSE;
    }

    table->current_scope = new_scope;
    return GM_TRUE;
}


// 离开当前作用域
gm_bool_t leave_current_scope(SymbolTable *table)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_FALSE);

    if(table->current_scope && table->current_scope->parent)
    {
        Scope* parent = table->current_scope->parent;

        GM_FREE(table->current_scope);

        table->current_scope = parent;
    }
}


// 添加符号到当前作用域
SymbolEntry* add_symbol(SymbolTable *table, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == table, GM_NULL);

    SymbolEntry *entry = GM_NULL;
    entry = create_symbol_entry(name, table->current_scope->level);
    if(GM_NULL == entry)
    {
        GM_DEBUG(SMTC_TAG, "entry create_symbol_entry fail\n");
        return GM_NULL;
    }

    entry->next = table->current_scope->symbol;
    table->current_scope->symbol = entry;
    table->current_scope->count++;

    return entry;
}


// 查找符号
SymbolEntry* find_symbol(SymbolTable *table, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == table, GM_NULL);

    Scope *scope = GM_NULL;
    SymbolEntry *entry = GM_NULL;
    for(scope = table->current_scope; scope; scope = scope->parent)
    {
        for(entry = scope->symbol; entry; entry = entry->next)
        {
            if(GM_STRCMP(entry->name, name) == 0)
            {
                return entry;
            }
        }
    }

    return GM_NULL;
}

// 在当前作用域查找符号
SymbolEntry* find_symbol_current_scope(SymbolTable *table, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == name, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == table, GM_NULL);

    SymbolEntry *entry = GM_NULL;

    for(entry = table->current_scope->symbol; entry; entry = entry->next)
    {
        if(GM_STRCMP(entry->name, name) == 0)
        {
            return entry;
        }
    }

    return GM_NULL;
}

// 检查符号重定义
gm_bool_t check_redefinition(SymbolTable *table, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == name, GM_FALSE);

    SymbolEntry *p = find_symbol_current_scope(table, name);
    if(GM_NULL == p)
    {
        return GM_FALSE;
    }

    GM_DEBUG(SMTC_TAG, "in scope level = %d\n", p->scope_level);
    return GM_TRUE;
}

// 初始化符号表
SymbolTable *create_symbol_table(gm_void_t)
{
    SymbolTable *table = GM_NULL;
    table = (SymbolTable*)GM_MALLOC(sizeof(SymbolTable));
    if(GM_NULL == table)
    {
        GM_DEBUG(SMTC_TAG, "table GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)table, 0, sizeof(SymbolTable));
    table->global_scope = create_global_scope();
    if(GM_NULL == table->global_scope)
    {
        GM_DEBUG(SMTC_TAG, "table->global_scope\n");
        return GM_NULL;
    }

    table->current_scope = table->global_scope;

    return table;
}


// 模仿AST节点添加符号
gm_bool_t ast_add_symbol(SymbolTable *table, gm_char_t *name)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == name, GM_FALSE);

    gm_bool_t ret = GM_FALSE;
    ret = check_redefinition(table, name);

    if(GM_FALSE == ret)
    {
        add_symbol(table, name);
        return GM_TRUE;
    }

    return GM_FALSE;
}

gm_bool_t symbol_test(gm_void_t)
{
    SymbolTable *table = create_symbol_table();
    if(GM_NULL == table)
    {
        GM_DEBUG(SMTC_TAG, "create_symbol_table fail\n");
        return GM_FALSE;
    }

    gm_index_t i = 0;
    gm_bool_t status = GM_FALSE;
    SymbolEntry *entry = GM_NULL;

    // 全局作用域中定义一个标识符
    gm_char_t *global_scope[] = {"a", "happyhero", "happyhero123", "a123"};

    // enter_new_scope()

    for(i = 0; i < sizeof(global_scope) / sizeof(gm_char_t*); i++)
    {
        status = ast_add_symbol(table, global_scope[i]);
        if(GM_FALSE == status)
        {
            GM_DEBUG(SMTC_TAG, "symbol redefinition: %s, index = %d\n", global_scope[i], i);
            break;
        }
    }

    enter_new_scope(table);
    gm_char_t *global_scope1[] = {"a", "happyhero", "happyhero1", "a1"};

    for(i = 0; i < sizeof(global_scope1) / sizeof(gm_char_t*); i++)
    {
        status = ast_add_symbol(table, global_scope1[i]);
        if(GM_FALSE == status)
        {
            GM_DEBUG(SMTC_TAG, "symbol redefinition: %s, index = %d\n", global_scope1[i], i);
            break;
        }
    }

    // 查找
    gm_char_t *find_string[] = {"a", "happyhero", "happyhero1", "a123"};
    for(i = 0; i < sizeof(find_string) / sizeof(gm_char_t*); i++)
    {
        entry = find_symbol(table, find_string[i]);
        if(entry)
        {
            GM_DEBUG(SMTC_TAG, "find symbol: %s, scope level = %d\n", find_string[i], entry->scope_level);
        }
        else
        {
            GM_DEBUG(SMTC_TAG, "undefined symbol : %s\n", find_string[i]);
        }
    }


    if(status)
    {
        GM_DEBUG(SMTC_TAG, "test success\n");
    }

    return GM_TRUE;
}



#endif  // 作用域符号表操作


/****************************** test *****************************/

int semantic_test(void)
{
    symbol_test();


    return 0;
}



int semantic(void)
{
    GM_DEBUG(SMTC_TAG, "start\n");

    semantic_test();

    GM_DEBUG(SMTC_TAG, "finish\n");
    return 1;
}