// Screenshots (0x1fb70-0x1fc60). A file of its own: rend_do_screen_capture reads x and y again after every call, so the
// compiler did not see the body of rend_get_params. File name: ours.
#include "prism3d/main.h"
#include "prism3d/prism3d.h"
#include "prism3d/rend.h"
#include "p3/p3_math.h"
#include "p3/p3_render.h"

static void (*capture_list[4])(const hbmp_t *);
static unsigned int capture_count;

void rend_screen_capture(void (*func)(const hbmp_t *))
{
	capture_list[capture_count++] = func;
}

inline rect_t::rect_t(float _l, float _r, float _t, float _b)
{
	l = _l;
	r = _r;
	t = _t;
	b = _b;
}

void rend_do_screen_capture()
{
	int x, y;
	hbmp_t bmp;

	if (!capture_count)
		return;
	rend_get_params(&x, &y, 0);
	void *buffer = mem_sys_alloc(x * y * 3);
	rect_t r(0, (float)x, (float)y, 0);
	rend_get_image(buffer, &r);
	bmp.x_size = x;
	bmp.y_size = y;
	bmp.x_orig = x;
	bmp.y_orig = y;
	bmp.type = RGB;
	bmp.surface = buffer;
	while (capture_count > 0)
		capture_list[--capture_count](&bmp);
	mem_sys_free(buffer);
}
