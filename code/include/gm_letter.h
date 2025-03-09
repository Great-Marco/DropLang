
/***********************************************************

 * Copyright (c) 2025, Great Macro, All Rights Reserved.
 * File:        gm_letter.h
 * Date:        2025-02-15
 * Author:      Great Macro
 * Version:     1.0
 * Description: 对水滴语言支持的字母行声明和定义

 ***********************************************************/


#ifndef __GM_LETTER_H__

#define __GM_LETTER_H__

/* 字符表中字符样式 */
enum GM_LETTET
{
    GM_LETTET_MIN = -1,

    /********* 标识符样式 *********/
    GM_LETTET_0,
    GM_LETTET_1,
    GM_LETTET_2,
    GM_LETTET_3,
    GM_LETTET_4,
    GM_LETTET_5,
    GM_LETTET_6,
    GM_LETTET_7,
    GM_LETTET_8,
    GM_LETTET_9,

    GM_LETTET_A,
    GM_LETTET_B,
    GM_LETTET_C,
    GM_LETTET_D,
    GM_LETTET_E,
    GM_LETTET_F,
    GM_LETTET_G,
    GM_LETTET_H,
    GM_LETTET_I,
    GM_LETTET_J,
    GM_LETTET_K,
    GM_LETTET_L,
    GM_LETTET_M,
    GM_LETTET_N,
    GM_LETTET_O,
    GM_LETTET_P,
    GM_LETTET_Q,
    GM_LETTET_R,
    GM_LETTET_S,
    GM_LETTET_T,
    GM_LETTET_U,
    GM_LETTET_V,
    GM_LETTET_W,
    GM_LETTET_X,
    GM_LETTET_Y,
    GM_LETTET_Z,

    GM_LETTET_a,
    GM_LETTET_b,
    GM_LETTET_c,
    GM_LETTET_d,
    GM_LETTET_e,
    GM_LETTET_f,
    GM_LETTET_g,
    GM_LETTET_h,
    GM_LETTET_i,
    GM_LETTET_j,
    GM_LETTET_k,
    GM_LETTET_l,
    GM_LETTET_m,
    GM_LETTET_n,
    GM_LETTET_o,
    GM_LETTET_p,
    GM_LETTET_q,
    GM_LETTET_r,
    GM_LETTET_s,
    GM_LETTET_t,
    GM_LETTET_u,
    GM_LETTET_v,
    GM_LETTET_w,
    GM_LETTET_x,
    GM_LETTET_y,
    GM_LETTET_z,

    GM_LETTET_UNDERLINE,            // _ 下划线

    /********* 分隔符样式 *********/
    GM_LETTET_DOT,                  // . 点号
    GM_LETTET_SPACE,                //   空格
    GM_LETTET_COMMA,                // , 逗号
    GM_LETTET_SEMICOLON,            // ; 分号
    GM_LETTET_BACKSLASH,            // \ 反斜杠
    GM_LETTET_SINGLE_QUOTE,         // ' 单引号
    GM_LETTET_DOUBLE_QUOTE,         // " 双引号
    GM_LETTET_OPEN_CURLY,           // { 左花括号
    GM_LETTET_CLOSE_CURLY,          // } 右花括号
    GM_LETTET_OPEN_PAREN,           // ( 左圆栝号
    GM_LETTET_CLOSE_PAREN,          // ) 右圆栝号
    GM_LETTET_OPEN_BRACKET,         // [ 左方括号
    GM_LETTET_CLOSE_BRACKET,        // ] 右方括号


    /********* 运算符样式 *********/
    GM_LETTET_OR,                   // | 或
    GM_LETTET_AND,                  // & 与
    GM_LETTET_NOT,                  // ! 非
    GM_LETTET_XOR,                  // ^ 异或
    GM_LETTET_REVERSE,              // ~ 取反
    GM_LETTET_ADD,                  // + 加法
    GM_LETTET_SUB,                  // - 减法
    GM_LETTET_MUL,                  // * 乘法
    GM_LETTET_DIV,                  // / 除法
    GM_LETTET_MOD,                  // % 取模
    GM_LETTET_LESS,                 // < 小于
    GM_LETTET_GREAT,                // > 大于
    GM_LETTET_EQUAL,                // = 等于

    GM_LETTET_MAX
};
typedef enum GM_LETTET      GM_LETTET_E;


struct gm_letter
{
    gm_char_t letter;
    GM_LETTET_E style;
};
typedef struct gm_letter    gm_letter_t;
typedef struct gm_letter*   gm_letter_p;


#endif /* __GM_LETTER_H__ */
