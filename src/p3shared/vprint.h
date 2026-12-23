#ifndef VPRINT_H
#define VPRINT_H
#define VPRINT(cls, kind) \
void cls::v##kind(const char *format, va_list args) \
{ \
	char buf[0x2800]; \
	int n = v_snprintf(buf, sizeof(buf), "<%s> ", name); \
	v_vsnprintf0(buf + n, sizeof(buf) - n, format, args); \
	kind##_proc(buf); \
} \
\
void cls::kind(const char *format, ...) \
{ \
	va_list args; \
	va_start(args, format); \
	v##kind(format, args); \
	va_end(args); \
}
#endif
