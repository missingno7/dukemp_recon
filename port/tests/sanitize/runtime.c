/* AddressSanitizer for the PC build of tests (toolchain.cmake beside this file). The runtime of LLVM for Windows comes as a DLL for programs of
   Visual C++; this is the small part that each program has to bring along, written for MinGW, and the way of malloc and the functions of the
   C library to it (linker option --wrap). Compiled without a sanitizer. */
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <windows.h>

size_t __asan_shadow_memory_dynamic_address;
int __asan_option_detect_stack_use_after_return;

void __asan_init(void);
size_t __asan_get_shadow_memory_dynamic_address(void);
int __asan_should_detect_stack_use_after_return(void);
void __asan_register_globals(void *globals, size_t n);
void *__asan_malloc(size_t n);
void *__asan_calloc(size_t n, size_t size);
void *__asan_realloc(void *p, size_t n);
void __asan_free(void *p);
size_t __asan_msize(void *p);
void __asan_storeN(void *p, size_t n);
void __asan_loadN(const void *p, size_t n);
void __sanitizer_print_stack_trace(void);

/* The descriptions of the global variables of all units: the compiler puts them into .ASAN$GL, the linker sorts what follows the $. */
struct asan_global { size_t address, size, size_with_redzone, name, module, dynamic_init, location, odr; };
__attribute__((section(".ASAN$GA"), used)) static struct asan_global first_global;
__attribute__((section(".ASAN$GZ"), used)) static struct asan_global last_global;

static int start(void)
{
	struct asan_global *g;
	__asan_init();
	__asan_shadow_memory_dynamic_address = __asan_get_shadow_memory_dynamic_address();
	__asan_option_detect_stack_use_after_return = __asan_should_detect_stack_use_after_return();
	for (g = &first_global + 1; g < &last_global; g++)  /* gaps are zero */
		if (g->address)
			__asan_register_globals(g, 1);
	return 0;
}
__attribute__((section(".CRT$XIB"), used)) static int (*start_entry)(void) = start;

void *__wrap_malloc(size_t n) { return __asan_malloc(n); }
void *__wrap_calloc(size_t n, size_t size) { return __asan_calloc(n, size); }
void *__wrap_realloc(void *p, size_t n) { return __asan_realloc(p, n); }
void __wrap_free(void *p) { __asan_free(p); }
size_t __wrap__msize(void *p) { return __asan_msize(p); }
char *__wrap__strdup(const char *s) { size_t n = strlen(s) + 1; return memcpy(__asan_malloc(n), s, n); }
char *__wrap_strdup(const char *s) { return __wrap__strdup(s); }

#define STRING(type, name, parameters, arguments) type __asan_wrap_##name parameters; type __wrap_##name parameters { return __asan_wrap_##name arguments; }
STRING(char *, strcpy, (char *d, const char *s), (d, s))
STRING(char *, strcat, (char *d, const char *s), (d, s))
STRING(char *, strncpy, (char *d, const char *s, size_t n), (d, s, n))
STRING(char *, strncat, (char *d, const char *s, size_t n), (d, s, n))
STRING(int, strcmp, (const char *d, const char *s), (d, s))
STRING(int, strncmp, (const char *d, const char *s, size_t n), (d, s, n))
STRING(int, memcmp, (const void *d, const void *s, size_t n), (d, s, n))
STRING(size_t, strlen, (const char *s), (s))
STRING(char *, strchr, (const char *s, int c), (s, c))
STRING(char *, strrchr, (const char *s, int c), (s, c))
STRING(char *, strstr, (const char *s, const char *t), (s, t))

/* What the C library writes or reads in memory of the program. The original of each: straight from the DLL, because the linker makes __real_ the function here again. */
static void *original(const char *name) { return (void *)GetProcAddress(GetModuleHandleA("msvcrt.dll"), name); }
#define ORIGINAL(type, name, parameters) static type (*real) parameters; if (!real) real = (type (*) parameters)original(name)

int __wrap__vsnprintf(char *d, size_t n, const char *f, va_list a)
{
	int r;
	ORIGINAL(int, "_vsnprintf", (char *, size_t, const char *, va_list));
	r = real(d, n, f, a);
	if (d && n)
		__asan_storeN(d, r < 0 || (size_t)r >= n ? n : (size_t)r + 1);
	return r;
}
int __wrap_vsprintf(char *d, const char *f, va_list a)
{
	int r;
	ORIGINAL(int, "vsprintf", (char *, const char *, va_list));
	r = real(d, f, a);
	__asan_storeN(d, r < 0 ? 1 : (size_t)r + 1);
	return r;
}
int __wrap_sprintf(char *d, const char *f, ...)
{
	int r;
	va_list a;
	va_start(a, f);
	r = __wrap_vsprintf(d, f, a);
	va_end(a);
	return r;
}
size_t __wrap_fread(void *d, size_t n, size_t m, FILE *f)
{
	ORIGINAL(size_t, "fread", (void *, size_t, size_t, FILE *));
	if (n && m)
		__asan_storeN(d, n * m);
	return real(d, n, m, f);
}
int __wrap__read(int f, void *d, unsigned int n)
{
	ORIGINAL(int, "_read", (int, void *, unsigned int));
	if (n)
		__asan_storeN(d, n);
	return real(f, d, n);
}
int __wrap__write(int f, const void *s, unsigned int n)
{
	ORIGINAL(int, "_write", (int, const void *, unsigned int));
	if (n)
		__asan_loadN(s, n);
	return real(f, s, n);
}
