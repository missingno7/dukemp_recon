// PCX images.
#include "plugins/loaders.h"

void *ld_pcx_load(c_item_t *item);

c_item_ops ld_pcx_ops = { ld_pcx_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

void *ld_pcx_load(c_item_t *item)
{
	hbmp_t *image;
	struct _stat st;
	unsigned char *data, *pixels;
	unsigned int size, width, height, full_mips, mips, shift, x, y, palette_size;
	hbmp_type type;
	void *file = vfs_open(item->name, 0, 0666);
	if (!file) {
		error("can't load : %s (%s)", item->name, v_strerror(v_errno()));
		goto failed;
	}
	vfs_fstat(file, &st);
	size = st.st_size;
	data = (unsigned char *)mm_alloc_mem(size);
	vfs_read(file, data, size);
	vfs_close(file);
	width = pcx_x_size(data);
	height = pcx_y_size(data);
	if (BAD_TEXTURE_SIZE(width, height, 8)) {
		mm_free_mem(data);
		error("<pcx> wrong texture params");
		goto failed;
	}
	if (data[0x41] == 1) {
		type = PALLETIZED_RGBA;
		palette_size = 1024;
	} else {
		type = RGB;
		palette_size = 0;
	}
	full_mips = hbmp_mip_count(width, height);
	palette_size += hbmp_mem_size(width, height, full_mips, type);
	pixels = (unsigned char *)mm_alloc_mem(palette_size);
	if (type == PALLETIZED_RGBA)
		pcx_decode(pixels, data, size);
	else
		pcx_decode24(pixels, data, size);
	mips = __min(hbmp_mip_count(width, height), hbmp_mip_count(rend_max_texture_size()));
	shift = full_mips - mips;
	x = __max(1, width >> shift);
	y = __max(1, height >> shift);
	hbmp_build_mips(pixels, type, width, height);
	image = (hbmp_t *)ci_alloc_mem(item, hbmp_mem_size(x, y, mips, RGB) + sizeof(hbmp_t));
	image->surface = image + 1;
	image->x_size = x;
	image->y_size = y;
	image->x_orig = width;
	image->y_orig = height;
	image->mip_count = mips;
	image->type = RGB;
	image->next = 0;
	image->t.ctrl = 0;
	image->flags = 0;
	hbmp_convert(image->surface, pixels, RGB, type, width, height, full_mips, mips);
	mm_free_mem(data);
	mm_free_mem(pixels);
	goto done;
failed:
	image = (hbmp_t *)ci_alloc_mem(item, sizeof(hbmp_t) + 4);
	image->surface = image + 1;
	image->x_size = 1;
	image->y_size = 1;
	image->x_orig = 1;
	image->y_orig = 1;
	image->mip_count = 1;
	image->flags = 0;
	image->type = RGBA;
	*(unsigned long *)image->surface = 0xffff00ff;
done:
	item->flags |= CIF_MEM_VALID;
	ci_mlru_add(item);
	return image;
}

void ld_pcx_init()
{
	ld_pcx_ops.hw_load = rend_hw_load;
	ld_pcx_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_pcx_ops);
}

c_item_t *ld_pcx_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "pcx")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_pcx_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
