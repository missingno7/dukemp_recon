#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/p3_system.h"

// Set by p3d_init_cpu_trampoline. Exported name; that it belongs to this file is a guess (its place 0x4b96c is between the blocks of matrix.cpp and object_e.cpp).
extern "C" {
P3_API void *(*mm_memcpy)(void *, const void *, unsigned int);
}

int mbio_t::open(void *data, unsigned int n)
{
	base = (char *)data;
	ptr = (char *)data;
	size = n;
	return 0;
}

void *mbio_t::read(unsigned int n)
{
	void *p = ptr;
	if (ptr >= base + size)
		return NULL;
	ptr += n;
	return p;
}

void *mbio_t::read(void *d, unsigned int n)
{
	void *p = ptr;
	if (ptr >= base + size)
		return NULL;
	memcpy(d, ptr, n);
	ptr += n;
	return p;
}

void *mbio_t::write(unsigned int n)
{
	void *p = ptr;
	if (ptr >= base + size)
		return NULL;
	ptr += n;
	return p;
}

void *mbio_t::write(const void *s, unsigned int n)
{
	void *p = ptr;
	ptr = (char *)v_mempcpy(ptr, s, n);
	return p;
}

void *mbio_t::tell()
{
	return ptr;
}

void mbio_t::set(void *p)
{
	ptr = (char *)p;
}

void mbio_t::align(unsigned int n)
{
	ptr = (char *)(((unsigned int)ptr + n - 1) & ~(n - 1));
}

void mbio_t::seek(unsigned int offset, int origin)
{
	switch (origin) {
	case SEEK_SET:
		ptr = base + offset;
		break;
	case SEEK_CUR:
		ptr += offset;
		break;
	}
}
