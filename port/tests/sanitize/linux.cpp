// Only for the test program for Linux (toolchain-linux.cmake): stands between the program and the libraries that MemorySanitizer knows nothing about.
// OpenGL that draws nothing, but looks whether all it gets was ever written; memory of SDL counts as written; no waiting for the end of a frame,
// so with DUKEMP_STEP a long time of play takes a short one.
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#if __has_feature(memory_sanitizer)
#include <sanitizer/msan_interface.h>
#define WRITTEN(p, n) __msan_unpoison(p, n)
#define CHECK(p, n) __msan_check_mem_is_initialized(p, n)
extern "C" void forget_memory(void *p, unsigned int n) { __msan_allocated_memory(p, n); }  // overlay-linux.json
#else
#define WRITTEN(p, n) ((void)0)
#define CHECK(p, n) ((void)0)
#endif

static void *sdl_malloc(size_t n) { void *p = malloc(n); if (p) WRITTEN(p, n); return p; }
static void *sdl_calloc(size_t a, size_t b) { return calloc(a, b); }
static void *sdl_realloc(void *p, size_t n) { p = realloc(p, n); if (p) WRITTEN(p, n); return p; }
__attribute__((constructor)) static void start() { SDL_SetMemoryFunctions(sdl_malloc, sdl_calloc, sdl_realloc, free); }

typedef unsigned int u32;
static char *mapped;
static size_t mapped_size;

static int nothing(...) { return 0; }
static const char *get_string(u32) { return "OpenGL 3.3 that draws nothing"; }
static const char *get_stringi(u32, u32) { return "GL_none"; }
static void get_integer(u32 what, int *v) { *v = what == 0x821d ? 0 : 4096; }
static void generate(int n, u32 *v) { static u32 last; while (n--) *v++ = ++last; }
static void get_iv(u32, u32, int *v) { *v = 1; }
static void get_log(u32, int size, int *n, char *text) { if (n) *n = 0; if (size) *text = 0; }
static u32 create(...) { static u32 last; return ++last; }
static u32 complete(u32) { return 0x8cd5; }
static void image(u32, int, int, int w, int h, int, u32, u32, const void *p) { if (p) CHECK(p, (size_t)w * h * 4); }
static void sub_image(u32, int, int, int, int w, int h, u32, u32, const void *p) { if (p) CHECK(p, (size_t)w * h * 4); }
static void pixels(int, int, int w, int h, u32, u32, void *p) { memset(p, 0x40, (size_t)w * h * 4); }
static void *map(u32, size_t, size_t size, u32) { mapped = (char *)malloc(size); mapped_size = size; return mapped; }
static unsigned char unmap(u32)
{
	// Behind the last value of an array there are up to three bytes that nobody writes
#if __has_feature(memory_sanitizer)
	for (size_t i = 0; i < mapped_size; i++) {
		long k = __msan_test_shadow(mapped + i, mapped_size - i);
		if (k < 0)
			break;
		i += k;
		size_t e = i;
		while (e < mapped_size && __msan_test_shadow(mapped + e, 1) >= 0)
			e++;
		if (e - i > 3 && e < mapped_size) {
			CHECK(mapped + i, e - i);
			break;
		}
		i = e;
	}
#endif
	free(mapped);
	return 1;
}
static void vector4(int, int n, const float *v) { CHECK(v, n * 16); }
static void matrix4(int, int n, unsigned char, const float *v) { CHECK(v, n * 64); }

extern "C" {
SDL_FunctionPointer __wrap_SDL_GL_GetProcAddress(const char *name)
{
	static const struct { const char *name; void *f; } known[] = {
		{ "glGetString", (void *)get_string }, { "glGetStringi", (void *)get_stringi }, { "glGetIntegerv", (void *)get_integer }, { "glCreateShader", (void *)create },
		{ "glCreateProgram", (void *)create }, { "glGetShaderiv", (void *)get_iv }, { "glGetProgramiv", (void *)get_iv }, { "glGetShaderInfoLog", (void *)get_log },
		{ "glGetProgramInfoLog", (void *)get_log }, { "glCheckFramebufferStatus", (void *)complete }, { "glTexImage2D", (void *)image }, { "glTexSubImage2D", (void *)sub_image },
		{ "glReadPixels", (void *)pixels }, { "glMapBufferRange", (void *)map }, { "glUnmapBuffer", (void *)unmap }, { "glUniform4fv", (void *)vector4 }, { "glUniformMatrix4fv", (void *)matrix4 } };
	for (auto &k : known)
		if (!strcmp(k.name, name))
			return (SDL_FunctionPointer)k.f;
	return !strncmp(name, "glGen", 5) && strcmp(name, "glGenerateMipmap") ? (SDL_FunctionPointer)generate : (SDL_FunctionPointer)nothing;
}

static int context;
static SDL_GLContext current;
SDL_GLContext __wrap_SDL_GL_CreateContext(SDL_Window *) { return current = (SDL_GLContext)&context; }
SDL_GLContext __wrap_SDL_GL_GetCurrentContext() { return current; }
bool __wrap_SDL_GL_DestroyContext(SDL_GLContext) { current = 0; return true; }
bool __wrap_SDL_GL_SwapWindow(SDL_Window *) { return true; }
bool __wrap_SDL_GL_SetSwapInterval(int) { return true; }
void __wrap_SDL_DelayPrecise(Uint64) {}
SDL_Window *__real_SDL_CreateWindow(const char *, int, int, SDL_WindowFlags);
SDL_Window *__wrap_SDL_CreateWindow(const char *t, int w, int h, SDL_WindowFlags f) { return __real_SDL_CreateWindow(t, w, h, f & ~SDL_WINDOW_OPENGL); }
bool __real_SDL_PollEvent(SDL_Event *);
bool __wrap_SDL_PollEvent(SDL_Event *e) { if (e) WRITTEN(e, sizeof(*e)); return __real_SDL_PollEvent(e); }
#define SIZE(name) \
	bool __real_##name(SDL_Window *, int *, int *); \
	bool __wrap_##name(SDL_Window *s, int *w, int *h) { if (w) WRITTEN(w, 4); if (h) WRITTEN(h, 4); return __real_##name(s, w, h); }
SIZE(SDL_GetWindowSize)
SIZE(SDL_GetWindowSizeInPixels)
SIZE(SDL_GetWindowPosition)
bool __real_SDL_GetPathInfo(const char *, SDL_PathInfo *);
bool __wrap_SDL_GetPathInfo(const char *p, SDL_PathInfo *i) { if (i) WRITTEN(i, sizeof(*i)); return __real_SDL_GetPathInfo(p, i); }
}

// Text functions of SDL
#include <stdarg.h>
extern "C" {
int __wrap_SDL_snprintf(char *to, size_t size, const char *format, ...) { va_list a; va_start(a, format); int n = vsnprintf(to, size, format, a); va_end(a); return n; }
int __wrap_SDL_sscanf(const char *from, const char *format, ...) { va_list a; va_start(a, format); int n = vsscanf(from, format, a); va_end(a); return n; }
size_t __wrap_SDL_strlcpy(char *to, const char *from, size_t size) { return snprintf(to, size, "%s", from); }
size_t __wrap_SDL_strlcat(char *to, const char *from, size_t size) { size_t n = strlen(to); return n + snprintf(to + n, size - n, "%s", from); }
}
