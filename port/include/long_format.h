// The game writes %ld, %lu, %lx for its `long', which has 32 bits. Where long has 64 bits, the C library must be told int: sscanf would write
// eight bytes into a variable of four. long_format gives the text without these l (not in %lf, which sscanf needs, and not in %lld).
#ifndef PORT_LONG_FORMAT_H
#define PORT_LONG_FORMAT_H
#include <string.h>

inline const char *long_format(char *buf, size_t size, const char *f)
{
	if (!strstr(f, "l") || strlen(f) >= size)
		return f;
	char *d = buf;
	while (*f) {
		if (*f != '%') {
			*d++ = *f++;
			continue;
		}
		*d++ = *f++;
		while (*f && strchr("-+ #0123456789.*'[", *f)) {  // flags, width, and a set of characters of sscanf
			if (*f == '[') {
				do *d++ = *f++; while (*f && *f != ']');
				break;
			}
			*d++ = *f++;
		}
		if (*f == 'l' && f[1] && strchr("diuxXo", f[1]))
			f++;
		if (*f)
			*d++ = *f++;
	}
	*d = 0;
	return buf;
}

#endif
