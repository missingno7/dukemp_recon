// Entity definition files.
#include <new.h>
#include "p3/p3_defs.h"
#include "plugins/loaders.h"

void *ld_def_load(c_item_t *item);
void ld_def_free(c_item_t *item);

c_item_ops ld_def_ops = { ld_def_load, ld_def_free, 0, 0, 0, ld_destroy, -1, -1 };

#define DEF_POOL_SIZE sizeof(def_pool_t)  // def_pool_t is declared without its members in p3_defs.h

void *ld_def_load(c_item_t *item)
{
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("can't read data definition file %s (%s)", item->name, v_strerror(v_errno()));
		return 0;
	}
	def_pool_t *pool = new (operator new(DEF_POOL_SIZE)) def_pool_t;
	v_strncpy0((char *)pool, item->name, 64);
	pool->read_from(file);
	vfs_close(file);
	item->mem_data = pool;
	item->flags |= 8;
	ci_mlru_add(item);
	return pool;
}

void ld_def_free(c_item_t *item)
{
	delete (def_pool_t *)item->mem_data;
	item->mem_data = 0;
	if (item->flags & 1)
		ci_mlru_remove(item);
	item->flags &= ~8;
}

void ld_def_init()
{
	ci_makeup_ops(&ld_def_ops);
}

c_item_t *ld_def_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "def")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_def_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
