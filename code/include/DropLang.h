/***********************************************************

 * Copyright (c) 2025, Great Macro, All Rights Reserved.
 * File:        DropLang.h
 * Date:        2025-01-20
 * Author:      Great Macro
 * Version:     1.0
 * Description: 对通用内核链表的插入、删除、判空等操作进行声明和定义

 ***********************************************************/

#ifndef __DROPLANG_H__
#define __DROPLANG_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define GM_INLINE                       static inline
#define GM_LOCAL                        static
#define GM_CONST                        const
#define GM_PUBLIC

#define GM_NULL                         0
#define GM_FALSE                        0
#define GM_TRUE                         1
#define GM_INFINITE                     0xFFFFFFFF

#define DEBUG
#define GM_PARAM_TAG                    "Error"

#define GM_DEBUG(TAG, FMT, ...) \
    printf("%s [%s:%d] "FMT, TAG, __FUNCTION__, __LINE__, ##__VA_ARGS__)


#define GM_PUBLIC_PARAM_CHECK(param, ret) \
    do{ \
        if(param) {GM_DEBUG(GM_PARAM_TAG, "param is invaild\n"); return ret;} \
    }while(0)

#ifdef DEBUG
    #define GM_LOCAL_PARAM_CHECK(param, ret) \
        do{ \
            if(param) {GM_DEBUG(GM_PARAM_TAG, "param is invaild\n"); return ret;} \
        }while(0)
#else
    #define GM_LOCAL_PARAM_CHECK(param, ret) ((void*)0)
#endif

#define GM_PARAM_CHECK(param, ret) ((void*)0)


#define GM_FREE                         free
#define GM_STRLEN                       strlen
#define GM_STRCMP                       strcmp
#define GM_STRNCMP                       strncmp
#define GM_STRCAT                       strcat
#define GM_STRDUP                       strdup
#define GM_SPRINTF                      sprintf
#define GM_PRINTF                       printf
#define GM_REALLOC                      realloc
#define GM_MALLOC                       malloc
#define GM_MEMSET                       memset
#define GM_MEMCPY                       memcpy
#define GM_MEMCMP                       memcmp
#define GM_MEMMOVE                      memmove


typedef void                            gm_void_t;
typedef float                           gm_float_t;
typedef double                          gm_double_t;
typedef signed char                     gm_int8_t;
typedef signed short                    gm_int16_t;
typedef signed int                      gm_int32_t;
typedef signed long                     gm_base_t;

typedef unsigned char                   gm_uint8_t;
typedef unsigned short                  gm_uint16_t;
typedef unsigned int                    gm_uint32_t;
typedef unsigned long long              gm_uint64_t;
typedef unsigned long long              gm_ubase_t;



typedef gm_uint8_t                      gm_flag_t;
typedef gm_uint8_t                      gm_bool_t;
typedef gm_int8_t                       gm_char_t;
typedef gm_int32_t                      gm_enum_t;
typedef gm_uint8_t                      gm_uchar_t;
typedef gm_uint32_t                     gm_len_t;
typedef gm_uint32_t                     gm_index_t;
typedef gm_uint32_t                     gm_size_t;













#endif /* __DROPLANG_H__ */