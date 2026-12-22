// Bitmap helpers. hbmp_copy (between channel masks) is missing: it uses an inline bsr instruction.
#define P3_API __declspec(dllexport)
#include "p3/p3_image.h"
#include "p3/p3_render.h"
#include "p3/p3_system.h"
#include "p3/p3_containers.h"

inline unsigned char *copy_rgb(unsigned char *d, const unsigned char *s)
{
	*(unsigned short *)d = *(const unsigned short *)s;
	d[2] = s[2];
	return d + 3;
}

unsigned int hbmp_pixel_count(unsigned int w, unsigned int h, unsigned int mips)
{
	unsigned int x = w;
	unsigned int y = h;
	unsigned int n = 0;
	for (unsigned int i = 0; i < mips; i++) {
		n += x * y;
		if (x > 1)
			x >>= 1;
		if (y > 1)
			y >>= 1;
	}
	return n;
}

unsigned int hbmp_pixel_size(hbmp_type type)
{
	unsigned int size;
	switch (type) {
	case PALLETIZED_RGBA: size = 1; break;
	case PALLETIZED_RGB: size = 1; break;
	case RGB: size = 3; break;
	case RGBA: size = 4; break;
	case BGR: size = 3; break;
	case BGRA: size = 4; break;
	case PACKED_5551: size = 2; break;
	case LUMINANCE: size = 1; break;
	case LUMINANCE_ALPHA: size = 2; break;
	case ALPHA: size = 1; break;
	case INTENSITY: size = 1; break;
	default: return 0;
	}
	return size;
}

unsigned int hbmp_mem_size(unsigned int w, unsigned int h, unsigned int mips, hbmp_type type)
{
	unsigned int size = hbmp_pixel_size(type) * hbmp_pixel_count(w, h, mips);
	if (type == PALLETIZED_RGBA)
		size += 256 * 4;
	if (type == PALLETIZED_RGB)
		size += 256 * 3;
	return size;
}

unsigned int hbmp_mip_count(unsigned int size)
{
	return bit_size(size) + 1;
}

unsigned int hbmp_mip_count(unsigned int w, unsigned int h)
{
	return v_max(hbmp_mip_count(w), hbmp_mip_count(h));
}

// Sizes for a device that needs powers of two; false if the source fits already.
bool hbmp_build_compatible(hbmp_t *d, hbmp_t *s, bool square)
{
	if ((s->x_size & (s->x_size - 1)) || (s->y_size & (s->y_size - 1)) || (square && s->x_size != s->y_size)) {
		if (square) {
			int size = 1 << bit_size(v_max(s->x_size, s->y_size));
			d->x_size = size;
			d->y_size = size;
		} else {
			d->x_size = 1 << bit_size(s->x_size);
			d->y_size = 1 << bit_size(s->y_size);
		}
		d->mip_count = 1;
		d->type = s->type;
		d->flags = s->flags;
		return true;
	}
	return false;
}

void hbmp_build_change(unsigned char *d, hbmp_t *b, unsigned int size, unsigned int border)
{
	map_extract_patch(d, (const unsigned char *)b->surface, b->x_size, b->y_size,
		b->change.r - b->change.l, b->change.b - b->change.t, b->change.l, b->change.t, size, border);
}

void hbmp_build_mips(void *data, hbmp_type type, unsigned int w, unsigned int h)
{
	unsigned int mips = hbmp_mip_count(w, h);
	unsigned int size = hbmp_pixel_size(type);
	unsigned char *s, *d, *next;
	unsigned int i, x, y, xm, ym, nw, nh;
	int r, g, b, a;
#define TEXEL(x, y, c) s[((x) + (y) * w) * size + c]
#define AVERAGE(c) \
	((TEXEL(x, y, c) + TEXEL((x + 1) & xm, y & ym, c) + TEXEL(x & xm, (y + 1) & ym, c) + TEXEL((x + 1) & xm, (y + 1) & ym, c)) >> 2)
	switch (type) {
	case RGB:
	case BGR:
		s = (unsigned char *)data;
		d = s + w * h * size;
		for (i = 1; i < mips; i++) {
			next = d;
			xm = w - 1;
			ym = h - 1;
			nw = w > 1 ? w >> 1 : w;
			nh = h > 1 ? h >> 1 : h;
			for (y = 0; y < h; y += 2) {
				for (x = 0; x < w; x += 2) {
					r = AVERAGE(0);
					g = AVERAGE(1);
					b = AVERAGE(2);
					*d++ = r;
					*d++ = g;
					*d++ = b;
				}
			}
			s = next;
			w = nw;
			h = nh;
		}
		break;
	case RGBA:
	case BGRA:
		s = (unsigned char *)data;
		d = s + w * h * size;
		for (i = 1; i < mips; i++) {
			next = d;
			xm = w - 1;
			ym = h - 1;
			nw = w > 1 ? w >> 1 : w;
			nh = h > 1 ? h >> 1 : h;
			for (y = 0; y < h; y += 2) {
				for (x = 0; x < w; x += 2) {
					r = AVERAGE(0);
					g = AVERAGE(1);
					b = AVERAGE(2);
					a = AVERAGE(3);
					*d++ = r;
					*d++ = g;
					*d++ = b;
					*d++ = a;
				}
			}
			s = next;
			w = nw;
			h = nh;
		}
		break;
	}
}

// Skips the first levels of the source: it has mips of them, the destination dmips.
void hbmp_convert(void *dst, void *src, hbmp_type dtype, hbmp_type stype, unsigned int w, unsigned int h, unsigned int mips, unsigned int dmips)
{
	unsigned char *d = (unsigned char *)dst;
	unsigned char *s = (unsigned char *)src;
	unsigned int ssize = hbmp_pixel_size(stype);
	unsigned int dsize = hbmp_pixel_size(dtype);
	unsigned int pitch = w * dsize;
	while (dmips != mips) {
		s += w * h * ssize;
		if (w > 1)
			w >>= 1;
		if (h > 1)
			h >>= 1;
		mips--;
	}
	unsigned int n = hbmp_pixel_count(w, h, dmips);
	const unsigned char *palette;
	switch (stype) {
	case RGBA:
		switch (dtype) {
		case RGBA:
			mm_memcpy(d, s, n * 4);
			break;
		}
		break;
	case RGB:
		switch (dtype) {
		case RGB:
			mm_memcpy(d, s, n * 3);
			break;
		}
		break;
	case BGR:
		switch (dtype) {
		case RGB:
		case RGBA:
			while (n--) {
				d[0] = s[2];
				d[1] = s[1];
				d[2] = s[0];
				d += dsize;
				s += 3;
			}
			break;
		}
		break;
	case PALLETIZED_RGBA:
		switch (dtype) {
		case PALLETIZED_RGBA:
			memcpy(d, s, n + 256 * 4);
			break;
		case RGB:
		case RGBA:
			palette = s;
			s += 256 * 4;
			while (n--) {
				d = (unsigned char *)v_mempcpy(d, palette + *s++ * 4, dsize);
			}
			break;
		}
		break;
	case PALLETIZED_RGB:
		switch (dtype) {
		case PALLETIZED_RGB:
			memcpy(d, s, n + 256 * 3);
			break;
		case RGB:
			palette = s;
			s += 256 * 3;
			while (n--) {
				d = (unsigned char *)v_mempcpy(d, palette + *s++ * 3, 3);
			}
			break;
		}
		break;
	}
}

void hbmp_flip(hbmp_type type, unsigned int w, unsigned int h, void *data)
{
	unsigned char *p = (unsigned char *)data;
	unsigned char *a, *b;
	unsigned int x, y;
	switch (type) {
	case RGB:
	case BGR:
		for (y = 0; y < h >> 1; y++) {
			a = p + y * w * 3;
			b = p + (h - y - 1) * w * 3;
			for (x = 0; x < w * 3; x++)
				v_swap(*a++, *b++);
		}
		break;
	case RGBA:
	case BGRA:
		for (y = 0; y < h >> 1; y++) {
			a = p + y * w * 4;
			b = p + (h - y - 1) * w * 4;
			for (x = 0; x < w * 4; x++)
				v_swap(*a++, *b++);
		}
		break;
	}
}

// Writes a bitmap to a surface with the given channel masks.
void hbmp_fill(void *d, void *s, hbmp_type type, unsigned int w, unsigned int h, unsigned int pitch,
	unsigned int r, unsigned int g, unsigned int b, unsigned int a, unsigned int bits)
{
	unsigned int size = hbmp_pixel_size(type);
	unsigned int dsize = bits >> 3;
	switch (type) {
	case RGBA:
		hbmp_copy(d, s, w, h, pitch, w * 4, r, g, b, a, 0xff, 0xff00, 0xff0000, 0xff000000, dsize, size);
		break;
	case RGB:
		hbmp_copy(d, s, w, h, pitch, w * 3, r, g, b, a, 0xff, 0xff00, 0xff0000, 0, dsize, size);
		break;
	case BGRA:
		hbmp_copy(d, s, w, h, pitch, w * 4, r, g, b, a, 0xff0000, 0xff00, 0xff, 0xff000000, dsize, size);
		break;
	case BGR:
		hbmp_copy(d, s, w, h, pitch, w * 3, r, g, b, a, 0xff0000, 0xff00, 0xff, 0, dsize, size);
		break;
	}
}

// Nearest texel in 16.16 fixed point.
void hbmp_resample(hbmp_t *dst, const hbmp_t *src)
{
	LIST_CHECK();
	LIST_CHECK();
	LIST_CHECK();
	unsigned char *d = (unsigned char *)dst->surface;
	unsigned char *s = (unsigned char *)src->surface;
	unsigned int sw = src->x_size;
	unsigned int fx = 0;
	unsigned int fy = 0;
	unsigned int dx = ((unsigned int)src->x_size << 16) / dst->x_size;
	unsigned int dy = ((unsigned int)src->y_size << 16) / dst->y_size;
	unsigned int x, y;
	switch (dst->type) {
	case RGB:
	case BGR:
		for (y = 0; y < dst->y_size; y++) {
			for (x = 0; x < dst->x_size; x++) {
				d = copy_rgb(d, s + ((fy >> 16) * sw + (fx >> 16)) * 3);
				fx += dx;
			}
			fx = 0;
			fy += dy;
		}
		break;
	case RGBA:
	case BGRA:
		for (y = 0; y < dst->y_size; y++) {
			for (x = 0; x < dst->x_size; x++) {
				*(unsigned long *)d = ((unsigned long *)s)[(fy >> 16) * sw + (fx >> 16)];
				d += 4;
				fx += dx;
			}
			fx = 0;
			fy += dy;
		}
		break;
	}
}
