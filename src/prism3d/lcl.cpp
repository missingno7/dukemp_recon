// Localization: replaces @@tags@@ in texts. Addresses 0x1c2d0-0x1c55c. File name and names of what is not exported: ours.
#include "prism3d/prism3d.h"
#include "p3/p3_system.h"

#define V_MIN(a, b) ((a) < (b) ? (a) : (b))
#include <string.h>

typedef const char *(*lcl_func_t)(const char *tag);

static const char *no_translation(const char *tag);
static bool grow_buffer(int size);

static char *lcl_buf;
static int lcl_size;
static lcl_func_t lcl_func = no_translation;

static const char *no_translation(const char *)
{
	return "";
}

P3_EXPORT void lcl_api_request()
{
	grow_buffer(0x2000);
}

static bool grow_buffer(int size)
{
	if (lcl_buf) {
		mem_sys_free(lcl_buf);
		lcl_buf = 0;
	}
	lcl_size = size * 3 / 2;
	if (lcl_size) {
		lcl_buf = (char *)mem_sys_alloc(lcl_size);
		if (lcl_buf)
			return true;
	}
	lcl_size = 0;
	return false;
}

P3_EXPORT void lcl_api_release()
{
	grow_buffer(0);
}

P3_EXPORT void lcl_callback(lcl_func_t func)
{
	lcl_func = func;
}

