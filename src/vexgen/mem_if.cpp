// Interface table: pointers to functions of the host executable. File and function name: pmd.dll debug information.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_mm.h"
#include "p3/if_ci.h"

extern "C" { int (*mm_add_mem_pool)(void *, unsigned int); }
extern "C" { void *(*mm_remove_mem_pool)(int); }
extern "C" { int (*mm_register_loader)(void *, c_item_t *(*)(void *, memory_manager *, const char *), bool); }
extern "C" { void (*mm_unregister_loader)(int); }
extern "C" { int (*mm_register_hwtype)(const char *, int); }
extern "C" { int (*mm_unregister_hwtype)(int); }
extern "C" { c_item_t *(*mm_get_resource)(const char *); }
extern "C" { c_item_t *(*mm_precache)(const char *); }
extern "C" { c_item_t *(*mm_get_resource_fld)(const char *, void *, c_item_t *(*)(void *, memory_manager *, const char *)); }
extern "C" { c_item_t *(*mm_precache_fld)(const char *, void *, c_item_t *(*)(void *, memory_manager *, const char *)); }
extern "C" { c_item_t *(*mm_get_new_item)(); }
extern "C" { c_item_t *(*mm_get_new_anitem)(); }
extern "C" { void (*mm_release_item)(c_item_t *); }
extern "C" { void (*mm_hw_free_unreferenced)(int); }
extern "C" { void (*mm_mem_free_unreferenced)(int); }
extern "C" { void (*mm_hw_free_all)(int); }
extern "C" { void (*mm_mem_free_all)(int); }
extern "C" { int (*mm_remove_unreferenced)(int); }
extern "C" { void (*mm_modify_flags)(int, unsigned short, unsigned short); }
extern "C" { void (*mm_hw_free_unreferenced_ops)(c_item_ops *); }
extern "C" { void (*mm_hw_free_all_ops)(c_item_ops *); }
extern "C" { void (*mm_mem_free_unreferenced_ops)(c_item_ops *); }
extern "C" { void (*mm_mem_free_all_ops)(c_item_ops *); }
extern "C" { int (*mm_remove_unreferenced_ops)(c_item_ops *); }
extern "C" { void (*mm_child_remove_ops)(c_item_ops *); }
extern "C" { void (*mm_modify_flags_ops)(c_item_ops *, unsigned short, unsigned short); }
extern "C" { int (*mm_hwlru_free_last)(int); }
extern "C" { void *(*mm_alloc_mem)(unsigned int); }
extern "C" { void *(*mm_alloc_mem_fix)(unsigned int); }  // never looked up (pmd.dll debug information)
extern "C" { void (*mm_free_mem)(void *); }
extern "C" { void (*ci_hwlru_add)(c_item_t *); }
extern "C" { void (*ci_hwlru_remove)(c_item_t *); }
extern "C" { void (*ci_hwlru_move_to_start)(c_item_t *); }
extern "C" { void (*ci_mlru_add)(c_item_t *); }
extern "C" { void (*ci_mlru_remove)(c_item_t *); }
extern "C" { void (*ci_mlru_move_to_start)(c_item_t *); }
extern "C" { void *(*ci_alloc_mem)(c_item_t *, unsigned int); }
extern "C" { void *(*ci_alloc_mem_fix)(c_item_t *, unsigned int); }
extern "C" { void (*ci_free_mem)(c_item_t *); }
extern "C" { void (*ci_add_child)(c_item_t *, c_item_t *); }
extern "C" { void (*ci_remove_child)(c_item_t *); }
extern "C" { void (*ci_precache_remove)(c_item_t *); }
extern "C" { c_item_t *(*ci_get_parent)(c_item_t *); }
extern "C" { const char *(*ci_get_name)(c_item_t *); }
extern "C" { void (*ci_set_name)(c_item_t *, const char *); }
extern "C" { void (*ci_set_name_inval)(c_item_t *, const char *); }
extern "C" { int (*ci_inc_refs)(c_item_t *); }
extern "C" { int (*ci_dec_refs)(c_item_t *); }
extern "C" { void (*ci_makeup_ops)(c_item_ops *); }
extern "C" { void *(*citem_gen_mem_load)(c_item_t *); }
extern "C" { void (*citem_gen_mem_free)(c_item_t *); }
extern "C" { void (*citem_gen_mem_move)(c_item_t *, void *); }
extern "C" { void (*citem_gen_hw_load)(c_item_t *); }
extern "C" { void (*citem_gen_hw_free)(c_item_t *); }
extern "C" { void (*citem_gen_destroy)(c_item_t *); }
extern "C" { void *(*mem_sys_alloc)(unsigned int); }
extern "C" { void *(*mem_sys_realloc)(void *, unsigned int); }
extern "C" { void (*mem_sys_free)(void *); }

void mem_if_init(void *handle)
{
	mm_add_mem_pool = (int (*)(void *, unsigned int))GetProcAddress((HMODULE)handle, "mm_add_mem_pool");
	mm_remove_mem_pool = (void *(*)(int))GetProcAddress((HMODULE)handle, "mm_remove_mem_pool");
	mm_register_loader = (int (*)(void *, c_item_t *(*)(void *, memory_manager *, const char *), bool))GetProcAddress((HMODULE)handle, "mm_register_loader");
	mm_unregister_loader = (void (*)(int))GetProcAddress((HMODULE)handle, "mm_unregister_loader");
	mm_register_hwtype = (int (*)(const char *, int))GetProcAddress((HMODULE)handle, "mm_register_hwtype");
	mm_unregister_hwtype = (int (*)(int))GetProcAddress((HMODULE)handle, "mm_unregister_hwtype");
	mm_get_resource = (c_item_t *(*)(const char *))GetProcAddress((HMODULE)handle, "mm_get_resource");
	mm_precache = (c_item_t *(*)(const char *))GetProcAddress((HMODULE)handle, "mm_precache");
	mm_get_resource_fld = (c_item_t *(*)(const char *, void *, c_item_t *(*)(void *, memory_manager *, const char *)))GetProcAddress((HMODULE)handle, "mm_get_resource_fld");
	mm_precache_fld = (c_item_t *(*)(const char *, void *, c_item_t *(*)(void *, memory_manager *, const char *)))GetProcAddress((HMODULE)handle, "mm_precache_fld");
	mm_get_new_item = (c_item_t *(*)())GetProcAddress((HMODULE)handle, "mm_get_new_item");
	mm_get_new_anitem = (c_item_t *(*)())GetProcAddress((HMODULE)handle, "mm_get_new_anitem");
	mm_release_item = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "mm_release_item");
	mm_hw_free_unreferenced = (void (*)(int))GetProcAddress((HMODULE)handle, "mm_hw_free_unreferenced");
	mm_mem_free_unreferenced = (void (*)(int))GetProcAddress((HMODULE)handle, "mm_mem_free_unreferenced");
	mm_hw_free_all = (void (*)(int))GetProcAddress((HMODULE)handle, "mm_hw_free_all");
	mm_mem_free_all = (void (*)(int))GetProcAddress((HMODULE)handle, "mm_mem_free_all");
	mm_remove_unreferenced = (int (*)(int))GetProcAddress((HMODULE)handle, "mm_remove_unreferenced");
	mm_modify_flags = (void (*)(int, unsigned short, unsigned short))GetProcAddress((HMODULE)handle, "mm_modify_flags");
	mm_hw_free_unreferenced_ops = (void (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "mm_hw_free_unreferenced_ops");
	mm_hw_free_all_ops = (void (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "mm_hw_free_all_ops");
	mm_mem_free_unreferenced_ops = (void (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "mm_mem_free_unreferenced_ops");
	mm_mem_free_all_ops = (void (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "mm_mem_free_all_ops");
	mm_remove_unreferenced_ops = (int (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "mm_remove_unreferenced_ops");
	mm_child_remove_ops = (void (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "mm_child_remove_ops");
	mm_modify_flags_ops = (void (*)(c_item_ops *, unsigned short, unsigned short))GetProcAddress((HMODULE)handle, "mm_modify_flags_ops");
	mm_hwlru_free_last = (int (*)(int))GetProcAddress((HMODULE)handle, "mm_hwlru_free_last");
	mm_alloc_mem = (void *(*)(unsigned int))GetProcAddress((HMODULE)handle, "mm_alloc_mem");
	mm_free_mem = (void (*)(void *))GetProcAddress((HMODULE)handle, "mm_free_mem");
	ci_hwlru_add = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_hwlru_add");
	ci_hwlru_remove = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_hwlru_remove");
	ci_hwlru_move_to_start = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_hwlru_move_to_start");
	ci_mlru_add = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_mlru_add");
	ci_mlru_remove = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_mlru_remove");
	ci_mlru_move_to_start = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_mlru_move_to_start");
	ci_alloc_mem = (void *(*)(c_item_t *, unsigned int))GetProcAddress((HMODULE)handle, "ci_alloc_mem");
	ci_alloc_mem_fix = (void *(*)(c_item_t *, unsigned int))GetProcAddress((HMODULE)handle, "ci_alloc_mem_fix");
	ci_free_mem = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_free_mem");
	ci_add_child = (void (*)(c_item_t *, c_item_t *))GetProcAddress((HMODULE)handle, "ci_add_child");
	ci_remove_child = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_remove_child");
	ci_precache_remove = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_precache_remove");
	ci_get_parent = (c_item_t *(*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_get_parent");
	ci_get_name = (const char *(*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_get_name");
	ci_set_name = (void (*)(c_item_t *, const char *))GetProcAddress((HMODULE)handle, "ci_set_name");
	ci_set_name_inval = (void (*)(c_item_t *, const char *))GetProcAddress((HMODULE)handle, "ci_set_name_inval");
	ci_inc_refs = (int (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_inc_refs");
	ci_dec_refs = (int (*)(c_item_t *))GetProcAddress((HMODULE)handle, "ci_dec_refs");
	ci_makeup_ops = (void (*)(c_item_ops *))GetProcAddress((HMODULE)handle, "ci_makeup_ops");
	citem_gen_mem_load = (void *(*)(c_item_t *))GetProcAddress((HMODULE)handle, "citem_gen_mem_load");
	citem_gen_mem_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "citem_gen_mem_free");
	citem_gen_mem_move = (void (*)(c_item_t *, void *))GetProcAddress((HMODULE)handle, "citem_gen_mem_move");
	citem_gen_hw_load = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "citem_gen_hw_load");
	citem_gen_hw_free = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "citem_gen_hw_free");
	citem_gen_destroy = (void (*)(c_item_t *))GetProcAddress((HMODULE)handle, "citem_gen_destroy");
	mem_sys_alloc = (void *(*)(unsigned int))GetProcAddress((HMODULE)handle, "mem_sys_alloc");
	mem_sys_realloc = (void *(*)(void *, unsigned int))GetProcAddress((HMODULE)handle, "mem_sys_realloc");
	mem_sys_free = (void (*)(void *))GetProcAddress((HMODULE)handle, "mem_sys_free");
}
