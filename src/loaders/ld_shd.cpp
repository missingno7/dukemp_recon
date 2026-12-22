// Shaders.
#include <malloc.h>
#include <sys/stat.h>
#include "plugins/loaders.h"

struct shd_pass_t {  // size 0x28
	char unk_0[24];        // 0x0
	char *unk_18;          // 0x18
	char unk_1c[8];        // 0x1c
	char *unk_24;          // 0x24
};

struct shd_layer_t {  // size 0x38
	char unk_0[44];        // 0x0
	char *unk_2c;          // 0x2c
	int pass_count;        // 0x30
	shd_pass_t *passes;    // 0x34
};

struct shd_data_t {
	char unk_0[24];        // 0x0
	int layer_count;       // 0x18
	int item_count;        // 0x1c
	c_item_t **items;      // 0x20
	int unk_24;            // 0x24
	shd_layer_t *layers;   // 0x28
	char *unk_2c;          // 0x2c
	char *unk_30;          // 0x30
};

bool shd_parse(c_item_t *item, const char *text, int size, const char *name);

void *ld_shd_load(c_item_t *item);
void ld_shd_free(c_item_t *item);
void ld_shd_move(c_item_t *item, void *data);

c_item_ops ld_shd_ops = { ld_shd_load, ld_shd_free, ld_shd_move, 0, 0, ld_destroy, 0, -1 };

static int shd_user_type = 1;

void *ld_shd_load(c_item_t *item)
{
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("can't load : %s (%s)", item->name, v_strerror(v_errno()));
		file = vfs_open("specials/notfound.shd", 0, 0666);
		if (!file)
			return 0;
	}
	struct _stat status;
	vfs_fstat(file, &status);
	int size = status.st_size;
	char *text = (char *)_alloca(size);
	vfs_read(file, text, size);
	if (!shd_parse(item, text, size, item->name)) {
		error("<shd> error loading shader %s", item->name);
		return 0;
	}
	item->flags |= 8;
	ci_mlru_add(item);
	vfs_close(file);
	return item->mem_data;
}

void ld_shd_free(c_item_t *item)
{
	shd_data_t *shader = (shd_data_t *)ci_get_mem_nofail(item);
	for (int k = 0; k < shader->item_count; k++)
		ci_dec_refs(shader->items[k]);
	if (item->flags & 1)
		ci_mlru_remove(item);
	item->flags &= ~8;
	ci_free_mem(item);
}

#define MOVE(ptr) *(char **)&(ptr) -= delta

void ld_shd_move(c_item_t *item, void *data)
{
	int delta = (char *)item->mem_data - (char *)data;
	memcpy(data, item->mem_data, item->size);
	item->mem_data = data;
	shd_data_t *shader = (shd_data_t *)data;
	MOVE(shader->items);
	MOVE(shader->unk_2c);
	MOVE(shader->layers);
	MOVE(shader->unk_30);
	for (int k = 0; k < shader->layer_count; k++) {
		shd_layer_t *layer = &shader->layers[k];
		MOVE(layer->passes);
		MOVE(layer->unk_2c);
		for (int j = 0; j < layer->pass_count; j++) {
			shd_pass_t *pass = &layer->passes[j];
			MOVE(pass->unk_18);
			MOVE(pass->unk_24);
		}
	}
}

void ld_shd_init()
{
	ld_shd_ops.hw_load = rend_hw_shd_load;
	ld_shd_ops.hw_free = rend_hw_shd_free;
	ci_makeup_ops(&ld_shd_ops);
}

c_item_t *ld_shd_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "shd")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_shd_ops;
		item->manager = manager;
		item->user_p = &shd_user_type;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
