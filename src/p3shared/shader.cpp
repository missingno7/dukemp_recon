// Size of a shader in texels. File name: ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_render.h"
#include "citem.h"

void shader_t::layer_sizes(int *width, int *height)
{
	if (refx && refy) {
		*width = refx;
		*height = refy;
	} else if (pass_count && resource_count) {
		c_item_t *item = pass_table->layers->get_resource(0.0f);
		hbmp_t *bitmap = (hbmp_t *)item->get_mem_fix();
		*width = bitmap->x_orig;
		*height = bitmap->y_orig;
		item->unfix(1);
	} else {
		*width = 1;
		*height = 1;
	}
}
