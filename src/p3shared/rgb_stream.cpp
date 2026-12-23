// Plain versions of the colour stream functions; faster ones may be put into the rgb_stream_* pointers at start.
#define P3_API __declspec(dllexport)
#include "p3/p3_image.h"
#include "p3/p3_containers.h"

// The routines that p3d_init_cpu_trampoline chooses. Exported names; their .bss block (0xbd098) belongs to this file.
extern "C" {
P3_API void (__fastcall *rgb_stream_add)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);
P3_API void (__fastcall *rgb_stream_add_noalpha)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);
P3_API void (__fastcall *rgb_stream_scale)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int);
P3_API void (__fastcall *rgb_stream_scale_const)(unsigned long *, const unsigned long *, unsigned long, unsigned int);
P3_API void (__fastcall *rgb_stream_scaled_add)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int, unsigned int);
P3_API void (__fastcall *rgb_stream_scaled_add_noalpha)(unsigned long *, const unsigned long *, const unsigned long *, unsigned int, unsigned int);
}

void __fastcall default_rgb_stream_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	LIST_CHECK();
	while (n--)
		*d++ = rgb_add(*a++, *b++);
}

void __fastcall default_rgb_stream_add_noalpha(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	LIST_CHECK();
	while (n--)
		*d++ = rgb_add(*a++, *b++ & 0xffffff);
}

void __fastcall default_rgb_stream_scaled_add(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int scale, unsigned int n)
{
	LIST_CHECK();
	while (n--)
		*d++ = rgb_add(*a++, rgb_scale(*b++, scale));
}

void __fastcall default_rgb_stream_scaled_add_noalpha(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int scale, unsigned int n)
{
	LIST_CHECK();
	while (n--)
		*d++ = rgb_add(*a++, rgb_scale(*b++, scale) & 0xffffff);
}

void __fastcall default_rgb_stream_scale(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned int n)
{
	LIST_CHECK();
	while (n--)
		*d++ = rgb_scale(*a++, *b++);
}

void __fastcall default_rgb_stream_scale_const(unsigned long *d, const unsigned long *a, unsigned long scale, unsigned int n)
{
	LIST_CHECK();
	while (n--)
		*d++ = rgb_scale(*a++, scale);
}
