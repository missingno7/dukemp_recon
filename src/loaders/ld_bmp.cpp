// Windows bitmaps.
#include "plugins/loaders.h"

void *ld_bmp_load(c_item_t *item);

c_item_ops ld_bmp_ops = { ld_bmp_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

// Decodes a run length encoded 8 bit image; the palette is in front of the data.
void ld_bmp_unpack(unsigned char *dst, unsigned int width, unsigned int height, const unsigned char *src)
{
	const unsigned char *palette = src;
	unsigned int count = width * height;
	src += 1024;
	while (count--) {
		unsigned int color = *src * 4;
		dst[0] = palette[color + 2];
		dst[1] = palette[color + 1];
		dst[2] = palette[color];
		src++;
		dst += 3;
	}
}

void ld_bmp_init()
{
	ld_bmp_ops.hw_load = rend_hw_load;
	ld_bmp_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_bmp_ops);
}

c_item_t *ld_bmp_register(void *user, memory_manager *manager, const char *name)
{
	char ext[256];
	v_fnsplit(name, 0, 0, ext);
	if (!strcmp(ext, "bmp")) {
		c_item_t *item = mm_get_new_item();
		item->ci_ops = &ld_bmp_ops;
		item->manager = manager;
		ci_set_name(item, name);
		loaders_lock();
		return item;
	}
	return 0;
}
