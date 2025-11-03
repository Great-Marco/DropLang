
// 专门用来分配字符串内存的分离空闲链表


#include "gm_string.h"


// 哈希条目创建
GM_LOCAL gm_string_hash_t* gm_string_hash_create(gm_region_t *region, gm_size_t size)
{
    GM_PARAM_CHECK(GM_NULL == region, GM_NULL);

    gm_string_hash_t *item = gm_region_alloc(region, size);
    if(GM_NULL == item)
    {
        GM_DEBUG(UTILS_TAG, "item gm_region_alloc fail\n");
        return GM_NULL;
    }

    GM_MEMSET((gm_void_t*)item, 0, sizeof(gm_string_hash_t));

    return item;
}


// 哈希函数，待优化
GM_LOCAL gm_uint32_t gm_hash_string(gm_uint32_t* str, gm_int32_t length)
{
    GM_PARAM_CHECK(GM_NULL == str, 0);
    GM_PARAM_CHECK(0 >= length, 0);

    gm_uint32_t hash = 0;

    // 对于短字符串，使用简单快速的方法
    if(length <= 4)
    {
        GM_MEMCPY((gm_void_t*)&hash, str, length);
        return hash;
    }

    if (length <= 32)
    {
        hash = 0;
        for (gm_size_t i = 0; i < length; i++) 
        {
            hash = (hash << 5) ^ str[i];
        }
        return hash;
    }

    // 对于中等长度字符串，使用优化的FNV-1a
    if (length <= MAX_HASH_LENGTH)
    {
        hash = 2166136261u;
        for (size_t i = 0; i < length; i++)
        {
            hash = (hash ^ str[i]) * 16777619;
        }
        return hash;
    }

    // 对于长字符串，使用采样方法
    // 采样点：开头16字节 + 中间4个点 + 结尾16字节
    hash = 2166136261u;

    // 开头部分
    for (gm_size_t i = 0; i < 16 && i < length; i++)
    {
        hash = (hash ^ str[i]) * 16777619;
    }

    // 中间部分采样
    gm_size_t step = length / 5;
    for (gm_size_t i = 1; i <= 4; i++)
    {
        gm_size_t pos = i * step;
        if (pos < length)
        {
            hash = (hash ^ str[pos]) * 16777619;
        }
    }

    // 结尾部分
    gm_size_t end_start = (length > 16) ? length - 16 : 0;
    for (gm_size_t i = end_start; i < length; i++)
    {
        hash = (hash ^ str[i]) * 16777619;
    }

    // 最后加入长度信息
    return hash ^ (gm_uint32_t)length;
}

// 哈希查找，链地址法
GM_LOCAL gm_uint8_t* gm_string_hash_find(gm_string_hash_t *hash,
    gm_char_t *string, gm_int32_t length, gm_uint32_t hash_value)
{
    // GM_PARAM_CHECK(GM_NULL == hash, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == string, GM_NULL);

    gm_uint64_t a = 0;
    gm_uint64_t b = 0;
    gm_string_hash_t *p = GM_NULL;
    for(p = hash; p; p = p->next)
    {
        if(p->hash_value == hash_value && p->length == length)
        {
            // 优化重点：嵌入存储，直接采用64位整数比较大小
            if(p->storage == STORAGE_EMBEDDED)
            {
                GM_MEMCPY((gm_void_t*)&a, string, length);
                GM_MEMCPY((gm_void_t*)&b, p->embedded, length);
                if(a == b)
                {
                    return p->embedded;
                }
            }
            else
            {
                if(GM_MEMCMP(p->str_ptr, string, length) == 0)
                {
                    return p->str_ptr;
                }
            }
        }
    }

    return GM_NULL;
}

// 大字符串分配
GM_LOCAL gm_large_string_t* gm_large_string_alloc(gm_size_t size)
{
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

    return large;
}


// 大字符串释放
GM_LOCAL gm_bool_t gm_large_string_destroy(gm_large_string_t *large_string)
{
    GM_PARAM_CHECK(GM_NULL == large_string, GM_FALSE);

    gm_large_string_t *large = GM_NULL;
    gm_large_string_t *next_large = GM_NULL;

    // 释放所有大字符串
    for(large = large_string; large; large = next_large)
    {
        next_large = large->next;
        if(large->memory)
        {
            GM_FREE(large->memory);
        }

        GM_FREE(large);
    }

    return GM_TRUE;
}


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
        gm_large_string_t *large = gm_large_string_alloc(size);
        if(GM_NULL == large)
        {
            GM_DEBUG(UTILS_TAG, "large gm_large_string_alloc fail\n");
            return GM_NULL;
        }

        large->next = list->large_strings;
        list->large_strings = large;

        p_alloc = large->memory;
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
    gm_large_string_destroy(list->large_strings);

    GM_FREE(list);
    list = GM_NULL;

    return GM_TRUE;
}



// 字符串驻留表初始化
GM_PUBLIC gm_string_table_t* gm_string_table_create(void)
{
    gm_string_table_t *table = GM_NULL;


    table = (gm_string_table_t*)GM_MALLOC(sizeof(gm_string_table_t));
    if(GM_NULL == table)
    {
        GM_DEBUG(UTILS_TAG, "table GM_MALLOC fail\n");
        return GM_NULL;
    }

    table->region_strings = gm_region_create(REGION_SIZE);
    if(GM_NULL == table->region_strings)
    {
        GM_DEBUG(UTILS_TAG, "table->large_strings gm_region_create fail\n");

        GM_FREE(table);
        return GM_NULL;
    }

    table->large_strings = GM_NULL;

    GM_MEMSET(table->hash_table, 0, sizeof(gm_string_hash_t*) * STRING_HASH_TABLE_SIZE);


    return table;
}


// 字符串驻留表销毁
GM_PUBLIC gm_bool_t gm_string_table_destroy(gm_string_table_t *table)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_FALSE);

    // 清空哈希表
    GM_MEMSET(table->hash_table, 0, sizeof(gm_string_hash_t*) * STRING_HASH_TABLE_SIZE);

    // 释放所有小字符串区域
    if(table->region_strings)
    {
        gm_region_destroy(table->region_strings);
    }

    // 释放所有大字符串
    if(table->large_strings)
    {
        gm_large_string_destroy(table->large_strings);
    }

    GM_FREE(table);
    table = GM_NULL;

    return GM_TRUE;
}

// 从字符串表分配
GM_PUBLIC gm_uint8_t* gm_string_table_alloc(gm_string_table_t *table, gm_size_t size)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_NULL);

    gm_uint8_t *p_alloc = GM_NULL;

    // 小于大字符串临界值，从小字符串区域分配
    if(size < BIG_STRING_BOUNDARY_VALUE)
    {
        p_alloc = gm_region_alloc(table->region_strings, size);
        if(GM_NULL == p_alloc)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_block_alloc fail\n");
        }
    }
    // 直接从大字符串链表分配
    else
    {
        gm_large_string_t *large = gm_large_string_alloc(size);
        if(GM_NULL == large)
        {
            GM_DEBUG(UTILS_TAG, "large gm_large_string_alloc fail\n");
            return GM_NULL;
        }

        large->next = table->large_strings;
        table->large_strings = large;

        p_alloc = large->memory;
    }

    return p_alloc;
}


// 从字符串驻留表分配，返回一个字符串
GM_PUBLIC gm_uint8_t* gm_string_table_strdup
    (gm_string_table_t *table, gm_char_t *string, gm_int32_t length)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == string, GM_NULL);
    GM_PARAM_CHECK(0 >= length, GM_NULL);

    gm_uint8_t *p_alloc = GM_NULL;
    gm_string_hash_t *hash = GM_NULL;
    gm_string_hash_t *new_hash = GM_NULL;

    // 计算哈希值
    gm_uint32_t value = gm_hash_string(string, length);
    gm_uint32_t index = value % STRING_HASH_TABLE_SIZE;

    // 先从字符串驻留表进行哈希查找
    hash = table->hash_table[index];
    p_alloc = gm_string_hash_find(hash, string, length, value);
    if(GM_NULL == p_alloc)
    {
        GM_DEBUG(UTILS_TAG, "cant not find string, try alloc\n");

        // 复用小字符串区域，从中分配出一个哈希项条目
        new_hash = gm_string_hash_create(table->region_strings, sizeof(gm_string_hash_t));
        if(GM_NULL == new_hash)
        {
            GM_DEBUG(UTILS_TAG, "new hash gm_string_hash_create fail\n");
            return GM_NULL;
        }

        new_hash->length = length;
        new_hash->hash_value = value;

        // 短字符串直接采用嵌入式存储
        if(length < MAX_EMBEDDED_LENGTH)
        {
            new_hash->storage = STORAGE_EMBEDDED;

            GM_MEMCPY((gm_void_t*)new_hash->embedded, string, length);
            new_hash->embedded[length] = '\0';

            p_alloc = new_hash->embedded;
        }
        // 大字符串需要分配空间，并记录地址
        else
        {
            p_alloc = gm_string_table_alloc(table, length+1);
            if(GM_NULL == p_alloc)
            {
                GM_DEBUG(UTILS_TAG, "p_alloc gm_string_table_alloc fail\n");
                return GM_NULL;
            }

            GM_MEMCPY(p_alloc, string, length);
            p_alloc[length] = '\0';

            new_hash->storage = STORAGE_POINTER;
            new_hash->str_ptr = p_alloc;
        }

        // 头插法, 新分配的字符串添加到哈希表中
        new_hash->next =  table->hash_table[index];
        table->hash_table[index] = new_hash;
    }
    else
    {
        GM_DEBUG(UTILS_TAG, "find string and return\n");
    }

    return p_alloc;
}

GM_PUBLIC gm_uint8_t* gm_string_table_find
    (gm_string_table_t *table, gm_char_t *string, gm_int32_t length)
{
    GM_PARAM_CHECK(GM_NULL == table, GM_NULL);
    GM_PARAM_CHECK(GM_NULL == string, GM_NULL);
    GM_PARAM_CHECK(0 >= length, GM_NULL);

    gm_uint8_t *p_alloc = GM_NULL;
    gm_string_hash_t *hash = GM_NULL;

    // 计算哈希值
    gm_uint32_t value = gm_hash_string(string, length);
    gm_uint32_t index = value % STRING_HASH_TABLE_SIZE;

    // 先从字符串驻留表进行哈希查找
    hash = table->hash_table[index];
    p_alloc = gm_string_hash_find(hash, string, length, value);
    if(GM_NULL == p_alloc)
    {
        GM_DEBUG(UTILS_TAG, "cant not find string\n");
    }
    else
    {
        GM_DEBUG(UTILS_TAG, "find string and return\n");
    }

    return p_alloc;
}


gm_int32_t gm_debug_string(void)
{
    GM_DEBUG(UTILS_TAG, "start\n");

#if 0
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
#else

    gm_string_table_t *table = GM_NULL;
    gm_uint8_t *str = GM_NULL;
    gm_char_t *string = GM_NULL;

    table = gm_string_table_create();

    string = "Hap";
    for(int i = 0; i < 10; i++)
    {
        str = gm_string_table_strdup(table, string, strlen(string));
        if(GM_NULL == str)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_table_strdup fail, i = %d\n", i);
            break;
        }

        GM_DEBUG(UTILS_TAG, "gm_string_table_strdup success, i = %d\n", i);
    }

    string = "Hello World";
    for(int i = 0; i < 10; i++)
    {
        str = gm_string_table_strdup(table, string, strlen(string));
        if(GM_NULL == str)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_table_strdup fail, i = %d\n", i);
            break;
        }

        GM_DEBUG(UTILS_TAG, "gm_string_table_strdup success, i = %d\n", i);
    }

    gm_char_t tmp[201] = {0};
    for(int i = 0; i < 200; i++)
    {
        tmp[i] = 'X';
    }

    string = tmp;
    for(int i = 0; i < 10; i++)
    {
        str = gm_string_table_strdup(table, string, strlen(string));
        if(GM_NULL == str)
        {
            GM_DEBUG(UTILS_TAG, "gm_string_table_strdup fail, i = %d\n", i);
            break;
        }

        GM_DEBUG(UTILS_TAG, "gm_string_table_strdup success, i = %d\n", i);
    }


    // for(int i = 0; i < 100; i++)
    // {
    //     str = gm_string_table_alloc(table, 1500);
    //     if(GM_NULL == str)
    //     {
    //         GM_DEBUG(UTILS_TAG, "gm_string_table_alloc fail, i = %d\n", i);
    //         break;
    //     }

    //     GM_DEBUG(UTILS_TAG, "gm_string_table_alloc success, i = %d\n", i);
        

    // }


    // for(int i = 0; i < 1000; i++)
    // {
    //     str = gm_string_table_alloc(table, 15);
    //     if(GM_NULL == str)
    //     {
    //         GM_DEBUG(UTILS_TAG, "gm_string_table_alloc fail, i = %d\n", i);
    //         break;
    //     }

    //     GM_DEBUG(UTILS_TAG, "gm_string_table_alloc success, i = %d\n", i);

    // }

    // for(int i = 0; i < 1000*5; i++)
    // {
    //     str = gm_string_table_alloc(table, 128);
    //     if(GM_NULL == str)
    //     {
    //         GM_DEBUG(UTILS_TAG, "gm_string_table_alloc fail, i = %d\n", i);
    //         break;
    //     }

    //     GM_DEBUG(UTILS_TAG, "gm_string_table_alloc success, i = %d\n", i);
    // }

    gm_string_table_destroy(table);

#endif

    GM_DEBUG(UTILS_TAG, "finish\n");

    return 0;
}


