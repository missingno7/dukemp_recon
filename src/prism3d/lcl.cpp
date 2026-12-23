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

// Without a buffer the result goes to our own, which grows. A text without tags is returned itself.
P3_EXPORT const char *lcl_translate(const char *text, char *buf, int size)
{
	char *out, *d;
	const char *s, *p, *e, *t;
	int left, n;
	bool own, plain;
	char tag[256];

	if (buf) {
		out = buf;
		left = size;
		own = false;
	} else {
		out = lcl_buf;
		left = lcl_size;
		own = true;
	}
restart:
	d = out;
	s = text;
	plain = true;
	while (1) {
		p = strstr(s, "@@");
		if (!p) {
			if (plain)
				break;
			if (v_snprintf0(d, left, "%s", s) != -1)
				return out;
			if (own && grow_buffer(lcl_size)) {
				out = lcl_buf;
				left = lcl_size;
				goto restart;
			}
			goto fail;
		}
		plain = false;
		if (p - s >= left) {
			if (own && grow_buffer(lcl_size)) {
				out = lcl_buf;
				left = lcl_size;
				goto restart;
			}
			*d = '\0';
			goto fail;
		}
		d = v_stpncpy(d, s, p - s);
		*d = '\0';
		left -= p - s;
		e = strstr(p + 2, "@@");
		if (!e) {
			warning("<localize> cannot find end of tag '%s'", p + 2);
			return out;
		}
		s = e + 2;
		v_strncpy0(tag, p + 2, V_MIN(sizeof(tag), e - p - 1));
		t = lcl_func(tag);
		if (!t) {
			warning("<localize> tag '%s' translated to NULL", tag);
			t = "NULL";
		}
		n = v_snprintf0(d, left, "%s", t);
		if (n == -1) {
			if (own && grow_buffer(lcl_size)) {
				out = lcl_buf;
				left = lcl_size;
				goto restart;
			}
			goto fail;
		}
		d += n;
		left -= n;
	}
	return text;
fail:
	warning("<localize> supplied buffer too small");
	return out;
}
