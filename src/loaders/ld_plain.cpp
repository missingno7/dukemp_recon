// Any other file: loaded as it is, or part of a parent item.
#include <sys/stat.h>
#include "plugins/loaders.h"

void *ld_plain_load(c_item_t *item);

c_item_ops ld_plain_ops = { ld_plain_load, 0, 0, 0, 0, ld_destroy, -1, -1 };

void *ld_plain_load(c_item_t *item)
{
	void *data = 0;
	if (item->parent) {
		char *base = (char *)ci_get_mem_nofail(item->parent);
		if (!base)
			return 0;
		item->mem_data = (char *)item->mem_data + (unsigned int)base;
		data = item->mem_data;
		// Keeps the loaded children in front of the others.
		if (item->parent->first_child != item && !(item->group.prev->flags & 8)) {
			item->group.prev->group.next = item->group.next;
			if (item->group.prev->group.next)
				item->group.next->group.prev = item->group.prev;
			item->group.next = item->parent->first_child;
			item->group.next->group.prev = item;
			item->group.prev = 0;
			item->parent->first_child = item;
		}
		item->flags |= 8;
	} else {
		void *file = vfs_open(item->name, 0, 0666);
		if (!file) {
			error("<plain_loader> failed to open %s: %s", item->name, v_strerror(v_errno()));
			return 0;
		}
		struct _stat status;
		if (!vfs_fstat(file, &status)) {
			data = ci_alloc_mem(item, status.st_size);
			if (vfs_read(file, data, status.st_size) == status.st_size) {
				item->flags |= 8;
				ci_mlru_add(item);
			} else {
				error("<plain_loader> failed to read %s: %s", item->name, v_strerror(v_errno()));
				ci_free_mem(item);
				data = 0;
			}
		} else
			error("<plain_loader> failed to stat opened file %s: %s", item->name, v_strerror(v_errno()));
		vfs_close(file);
		if (!data)
			return 0;
	}
	return data;
}

c_item_t *ld_plain_register(void *user, memory_manager *manager, const char *name)
{
	c_item_t *item = mm_get_new_item();
	item->ci_ops = &ld_plain_ops;
	ci_set_name(item, name);
	loaders_lock();
	return item;
}

void ld_plain_init()
{
	ci_makeup_ops(&ld_plain_ops);
}
