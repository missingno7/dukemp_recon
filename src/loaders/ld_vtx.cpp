// Vertex textures.
#include "plugins/loaders.h"

void *ld_vtx_load(c_item_t *item);

c_item_ops ld_vtx_ops = { ld_vtx_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

void ld_vtx_init()
{
	ld_vtx_ops.hw_load = rend_hw_load;
	ld_vtx_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_vtx_ops);
}

c_item_t *ld_vtx_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "vtx")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_vtx_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
