#ifndef __GM_HASHTABLE_H__
#define __GM_HASHTABLE_H__

#include "gm_utils.h"
#include "gm_region.h"

typedef struct hash_entry
{
    gm_char_t *key;
    gm_void_t *value;
    struct hash_entry *next;    // 链地址法
} hash_entry_t;


typedef struct hashtable
{
    gm_size_t count;
    gm_size_t bucket_size;
    hash_entry_t **buckets;
    gm_region_t *pool;
} gm_hashtable_t;


typedef struct hashtable_iterator
{
    gm_hashtable_t *ht;
    gm_size_t current_buckets;
    hash_entry_t *current_entry;
} gm_hashtable_iterator_t;


GM_PUBLIC gm_hashtable_t* gm_hashtable_create(gm_size_t bucket_size, gm_size_t pool_size);
GM_PUBLIC gm_bool_t gm_hashtable_destroy(gm_hashtable_t *ht);
GM_PUBLIC gm_bool_t gm_hashtable_put(gm_hashtable_t *ht, gm_char_t *key, gm_void_t *value);
GM_PUBLIC gm_bool_t gm_hashtable_get(gm_hashtable_t *ht, gm_char_t *key, gm_void_t **value);
GM_PUBLIC gm_bool_t gm_hashtable_remove(gm_hashtable_t *ht, gm_char_t *key);


GM_PUBLIC gm_hashtable_iterator_t* gm_hashtable_iterator_create(gm_hashtable_t *ht);
GM_PUBLIC gm_bool_t gm_hashtable_iterator_next(gm_hashtable_iterator_t *it,
    gm_char_t **key, gm_void_t **value);
GM_PUBLIC gm_bool_t gm_hashtable_iterator_destroy(gm_hashtable_iterator_t *it);


#endif /* __GM_HASHTABLE_H__ */
