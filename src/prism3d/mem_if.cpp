// C interface of the memory manager. File name: ours; function names: export table; signatures: pmd.dll debug information.
#include "prism3d/core.h"
#include "prism3d/mem_inl.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"

int mm_add_mem_pool(void *mem, unsigned int size)
{
	return core->mm.add_mem_pool(mem, size);
}

void *mm_remove_mem_pool(int id)
{
	return core->mm.remove_mem_pool(id);
}

int mm_register_loader(void *loader, c_item_t *(*createfunc)(void *, memory_manager *, const char *), uchar_or_bool low_prio)
{
	return core->mm.register_loader(loader, createfunc, low_prio);
}

void mm_unregister_loader(int id)
{
	core->mm.unregister_loader(id);
}

int mm_register_hwtype(const char *name, int id)
{
	return core->mm.register_hwtype(name, id);
}

int mm_unregister_hwtype(int id)
{
	return core->mm.unregister_hwtype(id);
}

c_item_t *mm_get_resource(const char *name)
{
	return core->mm.get_resource(name);
}

c_item_t *mm_precache(const char *name)
{
	c_item_t *item = mm_get_resource(name);
	if (item)
		item->get_mem_inval(false);
	return item;
}

c_item_t *mm_get_resource_fld(const char *name, void *loader, c_item_t *(*createfunc)(void *, memory_manager *, const char *))
{
	return core->mm.get_resource_fld(name, loader, createfunc);
}

c_item_t *mm_precache_fld(const char *name, void *loader, c_item_t *(*createfunc)(void *, memory_manager *, const char *))
{
	c_item_t *item = mm_get_resource_fld(name, loader, createfunc);
	item->get_mem_inval(false);
	return item;
}

c_item_t *mm_get_new_item()
{
	return core->mm.get_new_item();
}

c_item_t *mm_get_new_anitem()
{
	return core->mm.get_new_anitem();
}

void mm_release_item(c_item_t *item)
{
	core->mm.release_item(item);
}

void mm_hw_free_unreferenced(int hw_type)
{
	core->mm.hw_free_unreferenced(hw_type);
}

void mm_mem_free_unreferenced(int res_type)
{
	core->mm.mem_free_unreferenced(res_type);
}

void mm_hw_free_all(int hw_type)
{
	core->mm.hw_free_all(hw_type);
}

void mm_mem_free_all(int res_type)
{
	core->mm.mem_free_all(res_type);
}

int mm_remove_unreferenced(int res_type)
{
	return core->mm.remove_unreferenced(res_type);
}

void mm_modify_flags(int res_type, unsigned short set, unsigned short clear)
{
	core->mm.modify_flags(res_type, set, clear);
}

void mm_hw_free_unreferenced_ops(c_item_ops *ops)
{
	core->mm.hw_free_unreferenced_ops(ops);
}

void mm_hw_free_all_ops(c_item_ops *ops)
{
	core->mm.hw_free_all_ops(ops);
}

void mm_mem_free_unreferenced_ops(c_item_ops *ops)
{
	core->mm.mem_free_unreferenced_ops(ops);
}

void mm_mem_free_all_ops(c_item_ops *ops)
{
	core->mm.mem_free_all_ops(ops);
}

int mm_remove_unreferenced_ops(c_item_ops *ops)
{
	return core->mm.remove_unreferenced_ops(ops);
}

void mm_child_remove_ops(c_item_ops *ops)
{
	core->mm.child_remove_ops(ops);
}

void mm_modify_flags_ops(c_item_ops *ops, unsigned short set, unsigned short clear)
{
	core->mm.modify_flags_ops(ops, set, clear);
}

void *mm_alloc_mem(unsigned int size)
{
	return core->mm.alloc_mem(size, 0);
}

void mm_free_mem(void *mem)
{
	core->mm.free_mem(mem);
}

void ci_hwlru_add(c_item_t *item)
{
	item->hwlru_add();
}

void ci_hwlru_remove(c_item_t *item)
{
	item->hwlru_remove();
}

void ci_hwlru_move_to_start(c_item_t *item)
{
	item->hwlru_move_to_start();
}

void ci_mlru_add(c_item_t *item)
{
	item->mlru_add();
}

void ci_mlru_remove(c_item_t *item)
{
	item->mlru_remove();
}

void ci_mlru_move_to_start(c_item_t *item)
{
	item->mlru_move_to_start();
}

void *ci_alloc_mem(c_item_t *item, unsigned int size)
{
	return item->manager->alloc_im(item, size);
}

void *ci_alloc_mem_fix(c_item_t *item, unsigned int size)
{
	void *mem = item->manager->alloc_im(item, size);
	if (mem)
		item->fixed++;
	return mem;
}

void ci_free_mem(c_item_t *item)
{
	item->manager->free_im(item);
}

void ci_add_child(c_item_t *item, c_item_t *child)
{
	item->manager->item_add_child(item, child);
}

void ci_remove_child(c_item_t *child)
{
	child->manager->item_remove_child(child);
}

void ci_precache_remove(c_item_t *item)
{
	item->manager->item_precache_remove(item);
}

c_item_t *ci_get_parent(c_item_t *item)
{
	return item->parent;
}

const char *ci_get_name(c_item_t *item)
{
	return item->name;
}

void ci_set_name(c_item_t *item, const char *name)
{
	item->set_name(name);
}

void ci_set_name_inval(c_item_t *item, const char *name)
{
	item->set_name_inval(name);
}

int ci_inc_refs(c_item_t *item)
{
	return ++item->refs;
}

int ci_dec_refs(c_item_t *item)
{
	if (--item->refs == 0)
		item->pre_free_and_destroy();
	return item->refs;
}

int mm_hwlru_free_last(int hw_type)
{
	return core->mm.hwlru_free_last(hw_type);
}

void ci_makeup_ops(c_item_ops *ops)
{
	if (!ops->load)
		ops->load = citem_gen_mem_load;
	if (!ops->free)
		ops->free = citem_gen_mem_free;
	if (!ops->move)
		ops->move = citem_gen_mem_move;
	if (!ops->destroy)
		ops->destroy = citem_gen_destroy;
}
