// Scripts, preprocessed unless they start with #!NOPROCESS.
#include "plugins/loaders.h"

void *ld_script_load(c_item_t *item);

c_item_ops ld_script_ops = { ld_script_load, 0, 0, 0, 0, ld_destroy, -1, -1 };

void ld_script_init()
{
	ci_makeup_ops(&ld_script_ops);
}

c_item_t *ld_script_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (strcmp(ext, "scr") && strcmp(ext, "sc"))
		return 0;
	c_item_t *item = mm_get_new_item();
	item->ci_ops = &ld_script_ops;
	item->manager = manager;
	ci_set_name(item, name);
	loaders_lock();
	return item;
}
