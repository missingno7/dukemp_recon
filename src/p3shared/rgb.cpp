// Arithmetic on packed colours, red in the low byte. Helper names are ours.
#define P3_API __declspec(dllexport)
#include "p3/p3_image.h"
#include "p3/p3_system.h"

inline unsigned int get_r(unsigned long c) { return c & 0xff; }
inline unsigned int get_g(unsigned long c) { return (c & 0xff00) >> 8; }
inline unsigned int get_b(unsigned long c) { return (c & 0xff0000) >> 16; }
inline unsigned long make_rgb(unsigned int r, unsigned int g, unsigned int b) { return r | (g << 8) | (b << 16); }

unsigned char rgb_add_table[0x10000];
unsigned char rgb_sub_table[0x10000];
unsigned char rgb_mul_table[0x10000];

void rgb_init()
{
	for (int a = 0; a < 256; a++) {
		for (int b = 0; b < 256; b++) {
			int i = b + (a << 8);
			rgb_add_table[i] = v_clamp(b + a, 0, 255);
			rgb_sub_table[i] = v_clamp(a - b, 0, 255);
			rgb_mul_table[i] = v_clamp((b * a) >> 8, 0, 255);
		}
	}
}

// rgb_add, rgb_sub and rgb_scale stood here: inline MMX assembly.

unsigned long rgb_add(unsigned long a, unsigned long b)
{
	if (!b)
		return a;
	__asm {
		movd mm0, a
		paddusb mm0, b
		movd eax, mm0
		emms
	}
}

unsigned long rgb_sub(unsigned long a, unsigned long b)
{
	if (!b)
		return a;
	__asm {
		movd mm0, a
		psubusb mm0, b
		movd eax, mm0
		emms
	}
}

unsigned long rgb_scale(unsigned long a, unsigned long b)
{
	if (!b || !a)
		return 0;
	__asm {
		punpcklbw mm0, a
		punpcklbw mm1, b
		psrlw mm0, 8
		psrlw mm1, 8
		pmullw mm0, mm1
		psrlw mm0, 8
		packuswb mm0, mm0
		movd eax, mm0
		emms
	}
}

unsigned long rgb_linear(unsigned long a, unsigned long b, unsigned int t)
{
	unsigned int s0 = (255 - t) << 8;
	unsigned int s1 = t << 8;
	return make_rgb(rgb_mul_table[get_r(a) | s0] + rgb_mul_table[get_r(b) | s1],
		rgb_mul_table[get_g(a) | s0] + rgb_mul_table[get_g(b) | s1],
		rgb_mul_table[get_b(a) | s0] + rgb_mul_table[get_b(b) | s1]) | 0xff000000;
}

unsigned int rgb_bilinear1(unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int s, unsigned int t)
{
	unsigned int nt = (255 - t) << 8;
	unsigned int st = t << 8;
	unsigned int left = rgb_mul_table[a | nt] + rgb_mul_table[b | st];
	unsigned int right = rgb_mul_table[c | nt] + rgb_mul_table[d | st];
	return rgb_mul_table[left | ((255 - s) << 8)] + rgb_mul_table[right | (s << 8)];
}

// The original never reads d and takes the last red value from b.
unsigned long rgb_bilinear(unsigned long a, unsigned long b, unsigned long c, unsigned long d, unsigned int s, unsigned int t)
{
	unsigned int s1 = s << 8;
	unsigned int t1 = t << 8;
	unsigned int s0 = (255 - s) << 8;
	unsigned int t0 = (255 - t) << 8;
#define BILINEAR(a, b, c, d) \
	(rgb_mul_table[(rgb_mul_table[a | t0] + rgb_mul_table[b | t1]) | s0] + rgb_mul_table[(rgb_mul_table[c | t0] + rgb_mul_table[d | t1]) | s1])
	return make_rgb(BILINEAR(get_r(a), get_r(b), get_r(c), get_r(b)),
		BILINEAR(get_g(a), get_g(b), get_g(c), get_g(c)),
		BILINEAR(get_b(a), get_b(b), get_b(c), get_b(c))) | 0xff000000;
}

unsigned long rgb_scaled_add(unsigned long a, unsigned long b, unsigned int scale)
{
	return rgb_add(a, rgb_scale(b, scale));
}

unsigned long rgb_scaled_sub(unsigned long a, unsigned long b, unsigned int scale)
{
	return rgb_sub(a, rgb_scale(b, scale));
}

unsigned long rgb_scale1(unsigned long c, unsigned int scale)
{
	scale = (scale << 8) & 0xff00;
	unsigned int r = rgb_mul_table[get_r(c) | scale];
	unsigned int g = rgb_mul_table[get_g(c) | scale];
	unsigned int b = rgb_mul_table[get_b(c) | scale];
	return make_rgb(r, g, b) | 0xff000000;
}

// Conversions of n pixels: first name the source format.
void rgb_rgba(unsigned char *d, const unsigned char *s, unsigned int n)
{
	while (n--) {
		d[0] = s[0];
		d[1] = s[1];
		d[2] = s[2];
		d[3] = 255;
		s += 3;
		d += 4;
	}
}

void rgba_rgb(unsigned char *d, const unsigned char *s, unsigned int n)
{
	while (n--) {
		d[0] = s[0];
		d[1] = s[1];
		d[2] = s[2];
		s += 4;
		d += 3;
	}
}

void rgb_bgra(unsigned char *d, const unsigned char *s, unsigned int n)
{
	while (n--) {
		d[0] = s[2];
		d[1] = s[1];
		d[2] = s[0];
		d[3] = 255;
		s += 3;
		d += 4;
	}
}

void rgba_bgra(unsigned char *d, const unsigned char *s, unsigned int n)
{
	while (n--) {
		d[0] = s[2];
		d[1] = s[1];
		d[2] = s[0];
		d[3] = s[3];
		s += 4;
		d += 4;
	}
}

void rgb_bgr(unsigned char *d, const unsigned char *s, unsigned int n)
{
	while (n--) {
		d[0] = s[2];
		d[1] = s[1];
		d[2] = s[0];
		s += 3;
		d += 3;
	}
}

// Exported by the original, does nothing and nobody calls it. That it stood in this file is a guess.
void scheise_diese()
{
}
