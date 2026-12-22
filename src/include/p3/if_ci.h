#ifndef IF_CI_H
#define IF_CI_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void, ci_hwlru_add, (c_item_t *));
P3_IF(void, ci_hwlru_remove, (c_item_t *));
P3_IF(void, ci_hwlru_move_to_start, (c_item_t *));
P3_IF(void, ci_mlru_add, (c_item_t *));
P3_IF(void, ci_mlru_remove, (c_item_t *));
P3_IF(void, ci_mlru_move_to_start, (c_item_t *));
P3_IF(void *, ci_alloc_mem, (c_item_t *, unsigned int));
P3_IF(void *, ci_alloc_mem_fix, (c_item_t *, unsigned int));
P3_IF(void, ci_free_mem, (c_item_t *));
P3_IF(void, ci_add_child, (c_item_t *, c_item_t *));
P3_IF(void, ci_remove_child, (c_item_t *));
P3_IF(void, ci_precache_remove, (c_item_t *));
P3_IF(c_item_t *, ci_get_parent, (c_item_t *));
P3_IF(const char *, ci_get_name, (c_item_t *));
P3_IF(void, ci_set_name, (c_item_t *, const char *));
P3_IF(void, ci_set_name_inval, (c_item_t *, const char *));
P3_IF(int, ci_inc_refs, (c_item_t *));
P3_IF(int, ci_dec_refs, (c_item_t *));
P3_IF(void, ci_makeup_ops, (c_item_ops *));
P3_IF(void *, citem_gen_mem_load, (c_item_t *));
P3_IF(void, citem_gen_mem_free, (c_item_t *));
P3_IF(void, citem_gen_mem_move, (c_item_t *, void *));
P3_IF(void, citem_gen_hw_load, (c_item_t *));
P3_IF(void, citem_gen_hw_free, (c_item_t *));
P3_IF(void, citem_gen_destroy, (c_item_t *));

#endif
