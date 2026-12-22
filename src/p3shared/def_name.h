#ifndef DEF_NAME_H
#define DEF_NAME_H
#include "p3/p3_system.h"
// Name with a two-digit index; without one when the index is negative. The helper is ours: its code is inline in def_obj_t and def_pool_t.
inline const char *indexed_name(char *buf, unsigned int size, const char *name, int i)
{
	if (i >= 0) {
		v_snprintf(buf, size, "%s%02d", name, i);
		buf[size - 1] = '\0';
		return buf;
	}
	return name;
}
#endif
