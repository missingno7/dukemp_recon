// PNG images.
#include "plugins/loaders.h"

void *ld_png_load(c_item_t *item);

c_item_ops ld_png_ops = { ld_png_load, 0, 0, 0, 0, ld_destroy, 1, -1 };

void ld_png_init()
{
	ld_png_ops.hw_load = rend_hw_load;
	ld_png_ops.hw_free = rend_hw_free;
	ci_makeup_ops(&ld_png_ops);
}

// ld_png_register (0x2840) is held out: not reconstructed.
