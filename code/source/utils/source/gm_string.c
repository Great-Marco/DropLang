
// 专门用来分配字符串内存的分离空闲链表


#include "gm_string.h"

// 获取字符串大小类别
GM_LOCAL STRING_SIZE_CLASS_E gm_string_block_get_size_class(gm_size_t size)
{
    if (size <= 7) return STRING_SIZE_CLASS_1_7;
    if (size <= 15) return STRING_SIZE_CLASS_8_15;
    if (size <= 23) return STRING_SIZE_CLASS_16_23;
    if (size <= 31) return STRING_SIZE_CLASS_24_31;
    if (size <= 63) return STRING_SIZE_CLASS_32_63;
    if (size <= 127) return STRING_SIZE_CLASS_64_127;
    if (size <= 511) return STRING_SIZE_CLASS_128_511;
    
    return STRING_SIZE_CLASS_MAX; // 对于大于512字节的字符串，使用特殊处理
}

// 获取类别对应的节点大小
GM_LOCAL gm_size_t gm_string_block_get_node_size(STRING_SIZE_CLASS_E size_class)
{
   switch (size_class)
   {
        case STRING_SIZE_CLASS_1_7: return 8;    // 7字节数据 + 1字节元数据
        case STRING_SIZE_CLASS_8_15: return 16;   // 15字节数据 + 1字节元数据
        case STRING_SIZE_CLASS_16_23: return 24; // 23字节数据 + 1字节元数据
        case STRING_SIZE_CLASS_24_31: return 32; // 31字节数据 + 1字节元数据
        case STRING_SIZE_CLASS_32_63: return 64;  // 63字节数据 + 1字节元数据
        case STRING_SIZE_CLASS_64_127: return 128; // 127字节数据 + 1字节元数据
        case STRING_SIZE_CLASS_128_511: return 512; // 511字节数据 + 1字节元数据
        default: return 0;
   }
}

// 创建一个相应大小的字符串
GM_LOCAL gm_string_block_t* gm_string_block_create(
    STRING_SIZE_CLASS_E size_class)
{
    gm_string_block_t *block = GM_NULL;

    block  = (gm_string_block_t*)GM_MALLOC(sizeof(gm_string_block_t));
    if(GM_NULL == block)
    {
        GM_DEBUG(UTILS_TAG, "block GM_MALLOC fail\n");
        return GM_NULL;
    }

    gm_size_t node_size = gm_string_block_get_node_size(size_class);
    if(node_size > 0)
    {
        block->node_size = node_size;
    }
    else // 没有找到合适的类，基本不会有这个情况
    {
        GM_FREE(block->memory);
    }

    gm_size_t capacity = sizeof(gm_uint8_t) * STRING_SIZE_CLASS_ALIGN_MAX;

    block->memory = GM_MALLOC(node_size * capacity);
    if(GM_NULL == block->memory)
    {
        GM_DEBUG(UTILS_TAG, "block->memory GM_MALLOC fail\n");
        return GM_NULL;
    }

    block->cur_num = 0;
    block->next = GM_NULL;
    block->capacity = capacity;
    block->node_size = node_size;
    block->next_alloc = block->memory;

    return block;
}

// 字符串块分配
GM_LOCAL gm_uint8_t* gm_string_block_alloc(gm_string_list_t *list, 
    STRING_SIZE_CLASS_E size_class)
{
    GM_PARAM_CHECK(GM_NULL == list, GM_NULL);

    gm_void_t *p_alloc = GM_NULL;
    gm_string_block_t *block = list->blocks[size_class];

    if(block)
    {
        if(block->cur_num < block->capacity)
        {
            p_alloc = block->next_alloc;
            block->next_alloc += block->node_size;
            block->cur_num++;
            return p_alloc;
        }
    }

    // 没有空闲块或者空间不足，创建新的内存块
    gm_string_block_t *new_block = gm_string_block_create(size_class);
    if(GM_NULL == new_block)
    {
        GM_DEBUG(UTILS_TAG, "new_block gm_string_block_create fail\n");
        return GM_NULL;
    }

    new_block->next = list->blocks[size_class];
    list->blocks[size_class] = new_block;

    p_alloc = new_block->next_alloc;
    new_block->next_alloc += new_block->node_size;
    new_block->cur_num++;
    return p_alloc;
}


// 大字符串分配
GM_LOCAL gm_uint8_t* gm_large_string_alloc(gm_string_list_t *list, gm_size_t size)
{
    GM_PARAM_CHECK(GM_NULL == list, GM_NULL);

    gm_large_string_t *large = GM_NULL;

    large = GM_MALLOC(sizeof(gm_large_string_t));
    if(GM_NULL == large)
    {
        GM_DEBUG(UTILS_TAG, "large GM_MALLOC fail\n");

        return GM_NULL;
    }

    large->memory = GM_MALLOC(sizeof(gm_uint8_t) * size);
    if(GM_NULL == large->memory)
    {
        GM_DEBUG(UTILS_TAG, "large->memory GM_MALLOC fail\n");

        GM_FREE(large);
        return GM_NULL;
    }

    large->next = list->large_strings;
    list->large_strings = large;

    return large->memory;
}

// 字符串列表初始化
GM_PUBLIC gm_string_list_t* gm_string_list_create(void)
{
    STRING_SIZE_CLASS_E i = 0;
    gm_bool_t ret = GM_FALSE;
    gm_string_list_t *p_list = GM_NULL;

    p_list = GM_MALLOC(sizeof(gm_string_list_t));
    if(GM_NULL == p_list)
    {
        GM_DEBUG(UTILS_TAG, "p_list GM_MALLOC fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)p_list, 0, sizeof(gm_string_list_t));

    return p_list;
}


// 从字符串列表中分配
GM_PUBLIC gm_uint8_t* gm_string_list_alloc(gm_string_list_t *list, gm_size_t size)
{
    GM_PARAM_CHECK(GM_NULL == list, GM_NULL);

    gm_uint8_t *p_alloc = GM_NULL;

    STRING_SIZE_CLASS_E size_class = STRING_SIZE_CLASS_1_7;
    size_class = gm_string_block_get_size_class(size);

    // 分配的内存可以从字符串块中分配
    if(size_class < STRING_SIZE_CLASS_MAX)
    {
        p_alloc = gm_string_block_alloc(list, size_class);
        if(GM_NULL == p_alloc)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_block_alloc fail\n");
        }
    }
    else
    {
        p_alloc = gm_large_string_alloc(list, size);
        if(GM_NULL == p_alloc)
        {
            GM_DEBUG(UTILS_TAG, "gm_large_string_alloc fail\n");
        }
    }

    return p_alloc;
}

// 字符串列表销毁
GM_PUBLIC gm_bool_t gm_string_list_destroy(gm_string_list_t *list)
{
    GM_PARAM_CHECK(GM_NULL == list, GM_FALSE);

    gm_large_string_t *large = GM_NULL;
    gm_large_string_t *next_large = GM_NULL;
    gm_string_block_t *block = GM_NULL;
    gm_string_block_t *next_block = GM_NULL;

    // 释放所有小字符串块
    for(STRING_SIZE_CLASS_E i = 0; i < STRING_SIZE_CLASS_MAX; i++)
    {
        // 头删法
        for(block = list->blocks[i]; block; block = next_block)
        {
            next_block = block->next;
            if(block->memory)
            {
                GM_FREE(block->memory);
            }

            GM_FREE(block);
        }
    }

    // 释放所有大字符串
    for(large = list->large_strings; large; large = next_large)
    {
        if(large->memory)
        {
            GM_FREE(large->memory);
        }

        GM_FREE(large);
    }

    GM_FREE(list);

    return GM_TRUE;
}



gm_int32_t gm_debug_string(void)
{
    GM_DEBUG(UTILS_TAG, "start\n");

    gm_string_list_t *list = GM_NULL;
    gm_uint8_t *str = GM_NULL;

    list = gm_string_list_create();


    for(int i = 0; i < 100; i++)
    {
        str = gm_string_list_alloc(list, 1500);
        if(GM_NULL == str)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_list_alloc fail, i = %d\n", i);
            break;
        }

        GM_DEBUG(UTILS_TAG, "gm_string_list_alloc success, i = %d\n", i);
        

    }

    
    for(int i = 0; i < 1000; i++)
    {
        str = gm_string_list_alloc(list, 15);
        if(GM_NULL == str)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_list_alloc fail, i = %d\n", i);
            break;
        }

        GM_DEBUG(UTILS_TAG, "gm_string_list_alloc success, i = %d\n", i);

    }

        for(int i = 0; i < 1000*5; i++)
    {
        str = gm_string_list_alloc(list, 128);
        if(GM_NULL == str)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_list_alloc fail, i = %d\n", i);
            break;
        }

        GM_DEBUG(UTILS_TAG, "gm_string_list_alloc success, i = %d\n", i);

    }

    gm_string_list_destroy(list);


    GM_DEBUG(UTILS_TAG, "finish\n");

    return 0;
}


