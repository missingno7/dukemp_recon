// PNG images.
#include "plugins/loaders.h"

void *ld_png_load(c_item_t *item);

c_item_ops ld_png_ops = { ld_png_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

// Memory for an image and its pixels behind it. An inline function: with the two statements written out temp and the surface change
// registers in ld_png_load. Name ours.
static inline hbmp_t *alloc_image(c_item_t *item, unsigned int size)
{
	hbmp_t *image = (hbmp_t *)ci_alloc_mem(item, size + sizeof(hbmp_t));
	image->surface = image + 1;
	return image;
}

void *ld_png_load(c_item_t *item)
{
	hbmp_t *image;
	struct _stat st;
	png_conv_struct_t conv;
	unsigned char *data, *temp;
	unsigned int size, width, height;
	hbmp_type type;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("<png> can't load : %s (%s)", item->name, v_strerror(v_errno()));
		goto failed;
	}
	vfs_fstat(file, &st);
	size = st.st_size;
	data = (unsigned char *)mm_alloc_mem(size);
	vfs_read(file, data, size);
	vfs_close(file);
	png_init_conv_struct(&conv, data, size);
	width = conv.width;
	height = conv.height;
	if (BAD_TEXTURE_SIZE(width, height, 8)) {
		mm_free_mem(data);
		error("<png> %s wrong texture params", item->name);
		error("<png> %dx%d", width, height);
		goto failed;
	}
	type = conv.type;
	image = alloc_image(item, hbmp_mem_size(width, height, 1, type));
	temp = (unsigned char *)mm_alloc_mem(conv.temp_size);
	if (png_decompress(&conv, image + 1, temp, data, size)) {
		error("<png> unable to decompress %s", item->name);
		ci_free_mem(item);
		mm_free_mem(temp);
		mm_free_mem(data);
		goto failed;
	}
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
	mm_free_mem(temp);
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

void ld_png_init()
{
	ld_png_ops.hw_load = rend_hw_load;
	ld_png_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_png_ops);
}

c_item_t *ld_png_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "png")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_png_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
