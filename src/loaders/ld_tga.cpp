// Targa images.
#include "plugins/loaders.h"

void *ld_tga_load(c_item_t *item);

c_item_ops ld_tga_ops = { ld_tga_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

void *ld_tga_load(c_item_t *item)
{
	hbmp_t *image;
	struct _stat st;
	unsigned char *data;
	unsigned int size, width, height;
	hbmp_type type;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("<tga> can't load : %s (%s)", item->name, v_strerror(v_errno()));
		goto failed;
	}
	vfs_fstat(file, &st);
	size = st.st_size;
	data = (unsigned char *)mm_alloc_mem(size);
	vfs_read(file, data, size);
	vfs_close(file);
	width = *(unsigned short *)(data + 0xc);
	height = *(unsigned short *)(data + 0xe);
	if (BAD_TEXTURE_SIZE(width, height, 32)) {
		mm_free_mem(data);
		error("<tga> %s wrong texture params", item->name);
		error("<tga> %dx%d", width, height);
		goto failed;
	}
	type = tga_type(data);
	image = (hbmp_t *)ci_alloc_mem(item, hbmp_mem_size(width, height, 1, type) + sizeof(hbmp_t));
	image->surface = image + 1;
	tga_decompress(image->surface, data);
	if (!(data[0x11] & 0x20))
		hbmp_flip(type, width, height, image + 1);
	image->x_size = width;
	image->y_size = height;
	image->x_orig = width;
	image->y_orig = height;
	image->mip_count = 1;
	image->type = type;
	image->next = 0;
	image->flags = 0;
	image->t.ctrl = 0;
	mm_free_mem(data);
	goto done;
failed:
	image = (hbmp_t *)ci_alloc_mem(item, sizeof(hbmp_t) + 4);
	image->surface = image + 1;
	image->x_size = 1;
	image->y_size = 1;
	image->x_orig = 1;
	image->y_orig = 1;
	image->flags = 0;
	image->mip_count = 1;
	image->type = RGBA;
	*(unsigned long *)image->surface = 0xffff00ff;
done:
	item->flags |= CIF_MEM_VALID;
	ci_mlru_add(item);
	return image;
}

void ld_tga_init()
{
	ld_tga_ops.hw_load = rend_hw_load;
	ld_tga_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_tga_ops);
}

c_item_t *ld_tga_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "tga")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_tga_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
