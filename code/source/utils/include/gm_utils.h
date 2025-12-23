#ifndef __UTILS_H__
#define __UTILS_H__

#include <DropLang.h>

#define UTILS_TAG       "utils"

GM_INLINE gm_bool_t check_is_direct_prefix(gm_char_t ch)
{
    return ch == '#';
}


GM_INLINE gm_bool_t check_is_num_prefix(gm_char_t ch)
{
    return ch >= '0' && ch <= '9';
}

GM_INLINE gm_bool_t check_is_identify_prefix(gm_char_t ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch == '_');
}

#endif /* __UTILS_H__ */