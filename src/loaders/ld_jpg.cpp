// JPEG images.
#include "p3/p3_image.h"
#include "plugins/loaders.h"

void *ld_jpg_load(c_item_t *item);

c_item_ops ld_jpg_ops = { ld_jpg_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

void *ld_jpg_load(c_item_t *item)
{
	hbmp_t *image;
	struct _stat st;
	unsigned char *data;
	unsigned int size, width, height;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("<jpg> can't load : %s (%s)", item->name, v_strerror(v_errno()));
		goto failed;
	}
	vfs_fstat(file, &st);
	size = st.st_size;
	data = (unsigned char *)mm_alloc_mem(size);
	vfs_read(file, data, size);
	vfs_close(file);
	if (!detect_jpeg(data)) {
		mm_free_mem(data);
		error("<jpg> %s is not jpg file!", item->name);
		goto failed;
	}
	if (!read_jpeg_header(data, size)) {
		mm_free_mem(data);
		error("<jpg> %s cannot read header file!", item->name);
		goto failed;
	}
	get_jpeg_size(&width, &height);
	if (BAD_TEXTURE_SIZE(width, height, 8)) {
		mm_free_mem(data);
		error("<jpg> %s wrong texture params", item->name);
		error("<jpg> %dx%d", width, height);
		goto failed;
	}
	image = (hbmp_t *)ci_alloc_mem(item, hbmp_mem_size(width, height, 1, RGB) + sizeof(hbmp_t));
	image->surface = image + 1;
	if (!decompress_jpeg(data, size, (unsigned char *)image->surface)) {
		ci_free_mem(item);
		mm_free_mem(data);
		error("<jpg> %s unsupported jpg format", item->name);
		goto failed;
	}
	image->x_size = width;
	image->y_size = height;
	image->x_orig = width;
	image->y_orig = height;
	image->mip_count = 1;
	image->type = RGB;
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

void ld_jpg_init()
{
	ld_jpg_ops.hw_load = rend_hw_load;
	ld_jpg_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_jpg_ops);
	jpeg_init();
}

void ld_jpg_shutdown()
{
	jpeg_free();
}

c_item_t *ld_jpg_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "jpg")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_jpg_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
