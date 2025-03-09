

/***********************************************************

 * Copyright (c) 2025, Great Macro, All Rights Reserved.
 * File:        gm_string.h
 * Date:        2025-02-15
 * Author:      Great Macro
 * Version:     1.0
 * Description: 对字符串进行声明和定义

 ***********************************************************/

#ifndef __GM_STRING_H__
#define __GM_STRING_H__


struct gm_string
{
    char *data;
    int  len;
    int  capacity;
};
typedef struct gm_string        gm_string_t;
typedef struct gm_string*       gm_string_p;



#endif /* __GM_STRING_H__ */