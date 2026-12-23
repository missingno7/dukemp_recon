#ifndef IF_MM_H
#define IF_MM_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(int, mm_add_mem_pool, (void *, unsigned int));
P3_IF(void *, mm_remove_mem_pool, (int));
P3_IF(int, mm_register_loader, (void *, c_item_t *(__cdecl *)(void *, memory_manager *, const char *), uchar_or_bool));  // CodeView of VC6 does not separate bool from unsigned char
P3_IF(void, mm_unregister_loader, (int));
P3_IF(int, mm_register_hwtype, (const char *, int));
P3_IF(int, mm_unregister_hwtype, (int));
P3_IF(c_item_t *, mm_get_resource, (const char *));
P3_IF(c_item_t *, mm_precache, (const char *));
P3_IF(c_item_t *, mm_get_resource_fld, (const char *, void *, c_item_t *(__cdecl *)(void *, memory_manager *, const char *)));
P3_IF(c_item_t *, mm_precache_fld, (const char *, void *, c_item_t *(__cdecl *)(void *, memory_manager *, const char *)));
P3_IF(c_item_t *, mm_get_new_item, ());
P3_IF(c_item_t *, mm_get_new_anitem, ());
P3_IF(void, mm_release_item, (c_item_t *));
P3_IF(void, mm_hw_free_unreferenced, (int));
P3_IF(void, mm_mem_free_unreferenced, (int));
P3_IF(void, mm_hw_free_all, (int));
P3_IF(void, mm_mem_free_all, (int));
P3_IF(int, mm_remove_unreferenced, (int));
P3_IF(void, mm_modify_flags, (int, unsigned short, unsigned short));
P3_IF(void, mm_hw_free_unreferenced_ops, (c_item_ops *));
P3_IF(void, mm_hw_free_all_ops, (c_item_ops *));
P3_IF(void, mm_mem_free_unreferenced_ops, (c_item_ops *));
P3_IF(void, mm_mem_free_all_ops, (c_item_ops *));
P3_IF(int, mm_remove_unreferenced_ops, (c_item_ops *));
P3_IF(void, mm_child_remove_ops, (c_item_ops *));
P3_IF(void, mm_modify_flags_ops, (c_item_ops *, unsigned short, unsigned short));
P3_IF(int, mm_hwlru_free_last, (int));
P3_IF(void *, mm_alloc_mem, (unsigned int));
P3_IF(void, mm_free_mem, (void *));
P3_IF(void *, mem_sys_alloc, (unsigned int));
P3_IF(void *, mem_sys_realloc, (void *, unsigned int));
P3_IF(void, mem_sys_free, (void *));
P3_IF_UNPROVEN(mem_info);  // (unsigned long *, unsigned long *, unsigned long *, unsigned long *); written out it moves two stack slots in actor_gibs_e (0x6a6e0)

#endif
