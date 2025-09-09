

#include "parser.h"
#include "DropLang.h"

#define MEMPOOL_CAPACITY        100


typedef struct mempool
{
    void *array;            // 元素数组
    gm_size_t stride;       // 每个元素的大小
    gm_size_t count;        // 目前元素的个数
    gm_size_t capacity;     // 内存池的容量

}MemPool;




typedef struct cstnode
{
    void* data;
    struct cstnode *parent;
    struct cstnode *rchild;
    struct cstnode *lchild;
}CSTNode;


typedef struct cst
{
    MemPool *pool;
    CSTNode *root;
    gm_size_t size;
    gm_size_t depth;
}CST;


MemPool *MemPool_Create(gm_size_t stride, gm_size_t capacity)
{
    MemPool *p = GM_NULL;
    GM_PARAM_CHECK(0 >= stride, GM_NULL);
    GM_PARAM_CHECK(0 >= capacity, GM_NULL);


    p = (MemPool*)GM_MALLOC(sizeof(MemPool));
    if(!p)
    {
        GM_DEBUG(PARSER_TAG, "MemPool GM_MALLOC fail\n");
        return GM_NULL;
    }

    p->array = GM_MALLOC(stride * capacity);
    if(!p->array)
    {
        GM_DEBUG(PARSER_TAG, "p->array GM_MALLOC fail\n");

        GM_FREE(p);
        return GM_NULL;
    }

    p->capacity = capacity;

    return p;
}

gm_bool_t MemPool_Release(MemPool *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    GM_FREE(p->array);
    GM_FREE(p);

    return GM_TRUE;
}


void* MemPool_Malloc(MemPool *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_NULL);

    if(p->count < p->capacity)
    {
        void *address = ((gm_char_t*)p->array) + p->count * p->stride;
        p->count++;

        return address;
    }

    // 动态扩容
    else
    {

        return GM_NULL;
    }

}


gm_bool_t MemPool_Free(MemPool *p)
{
    GM_PARAM_CHECK(GM_NULL == p, GM_FALSE);

    if(p->count < p->capacity)
    {
        void *address = ((gm_char_t*)p->array) + p->count * p->stride;
        GM_MEMSET(address, 0, p->stride);

        p->count--;
    }

    return GM_TRUE;
}



CSTNode* CSTNode_Init(CST *t, void *data)
{
    CSTNode *p = GM_NULL;
    GM_PARAM_CHECK(GM_NULL == t, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == data, GM_NULL);

    p = (CSTNode*)MemPool_Malloc(t->pool);
    if(!p)
    {
        GM_DEBUG(PARSER_TAG, "p MemPool_Malloc fail\n");

        return GM_NULL;
    }

    p->data = data;
    p->parent = GM_NULL;
    p->lchild = GM_NULL;
    p->rchild = GM_NULL;

    return p;
}

gm_bool_t CSTNode_Destroy(CST *t, CSTNode *node)
{
    gm_bool_t ret = GM_FALSE;
    GM_PARAM_CHECK(GM_NULL == t, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == node, GM_FALSE);

    node->parent = GM_NULL;
    node->lchild = GM_NULL;
    node->rchild = GM_NULL;

    MemPool_Free(t->pool);

    return ret;
}


CST* CST_Create(void *data)
{
    CST *t = GM_NULL;
    t = GM_MALLOC(sizeof(CST));
    if(!t)
    {
        GM_DEBUG(PARSER_TAG, "t GM_MALLOC fail\n");
        return GM_NULL;
    }

    t->pool = MemPool_Create(sizeof(CSTNode), MEMPOOL_CAPACITY);
    if(!t->pool)
    {
        GM_DEBUG(PARSER_TAG, "t->pool MemPool_Create fail\n");

        GM_FREE(t);
        return GM_NULL;
    }

    t->root = CSTNode_Init(t, data);
    if(!t->root)
    {
        GM_DEBUG(PARSER_TAG, "t->root CSTNode_Init fail\n");
        MemPool_Release(t->pool);

        GM_FREE(t);
        return GM_NULL;
    }

    t->size = 1;
    t->depth = 0;

}


gm_bool_t CST_Insert(CST *t, CSTNode *child)
{
    gm_bool_t ret = GM_FALSE;
    GM_PARAM_CHECK(GM_NULL == t, GM_FALSE);
    GM_PARAM_CHECK(GM_NULL == child, GM_FALSE);

    return ret;
}

gm_bool_t CST_Release(CST *t)
{
    gm_bool_t ret = GM_FALSE;
    GM_PARAM_CHECK(GM_NULL == t, GM_FALSE);


    MemPool_Release(t->pool);
    GM_FREE(t);

    return ret;
}



/********************** test *********************/


gm_index_t parser_var(gm_char_t **text, gm_index_t* pi)
{
    gm_char_t *p = text[*pi];
    // 分号识别
    if(';' == *p)
    {
        GM_DEBUG(PARSER_TAG, "identify ; end\n");
        return 0;
    }

    // 从text[i]中识别出标识符
    if('_' || ('a' <= *p && *p <= 'z') || ('A' <= *p && *p <= 'Z'))
    {
        GM_DEBUG(PARSER_TAG, "indentify var = %s\n", p);
        ++(*pi);
        return parser_var(text, pi);
    }

    // 逗号识别
    else if(',' == *p)
    {
        ++(*pi);
        GM_DEBUG(PARSER_TAG, "identify ,\n");
        return parser_var(text, pi);
    }

    // 识别出其他东西当成错误
    return -1;
}




int parser(void)
{
    GM_DEBUG(PARSER_TAG, "start\n");

    gm_char_t *text[] = {"int", "a", ",", "b", ";"};

    // 先识别出int
    gm_index_t i = 0;
    for(i = 0; i < sizeof(text) / sizeof(gm_char_t*); i++)
    {
        // 识别出int前缀，变量声明语句
        if(!GM_STRCMP(text[i], "int"))
        {
            ++i;
            parser_var(text, &i);
        }
        
    }




    GM_DEBUG(PARSER_TAG, "finish\n");
    return 1;
}

