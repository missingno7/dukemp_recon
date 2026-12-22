#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"

dstring_t::buf_t dstring_t::empty_buf;

dstring_t::buf_t *dstring_t::alloc_buf(unsigned int length)
{
	unsigned int size = buf_size(length);
	if (size <= 0x20)
		size = 0x20;
	else if (size <= 0x40)
		size = 0x40;
	else if (size <= 0x80)
		size = 0x80;
	else if (size > 0x80)
		size = (size + 3) & ~3;
	buf_t *b = (buf_t *)mem_sys_alloc(size);
	b->length = length;
	b->size = size - sizeof(buf_t);
	return b;
}

void dstring_t::free_buf(buf_t *b)
{
	if (!is_empty_buf(b))
		mem_sys_free(b);
}

dstring_t::buf_t *dstring_t::new_buf(const char *s, unsigned int length)
{
	buf_t *b;
	if (!length)
		b = get_empty();
	else {
		b = alloc_buf(length);
		*(char *)v_mempcpy(b + 1, s, length) = '\0';
	}
	return b;
}

dstring_t::dstring_t()
{
	text = (char *)(get_empty() + 1);
}

dstring_t::dstring_t(const char *s)
{
	text = (char *)(new_buf(s, strlen(s)) + 1);
}

dstring_t::dstring_t(const char *s, unsigned int length)
{
	text = (char *)(new_buf(s, length) + 1);
}

dstring_t::~dstring_t()
{
	free_buf(text_buf(text));
}

char *dstring_t::get_buf(unsigned int length)
{
	buf_t *b = text_buf(text);
	if (length + 1 > b->size) {
		buf_t *n = alloc_buf(length);
		*(char *)v_mempcpy(n + 1, b + 1, b->length) = '\0';
		free_buf(b);
		text = (char *)(n + 1);
	}
	text[length] = '\0';
	return text;
}

void dstring_t::rel_buf(long length)
{
	buf_t *b = text_buf(text);
	if (length < 0)
		length = strlen(text);
	b->length = length;
	text[length] = '\0';
}

void dstring_t::set(const char *s, unsigned int length)
{
	buf_t *b = text_buf(text);
	if (length + 1 > b->size) {
		buf_t *old = b;
		b = new_buf(s, length);
		free_buf(old);
		text = (char *)(b + 1);
	} else
		*(char *)v_mempcpy(text, s, length) = '\0';
	b->length = length;
}

void dstring_t::set(const char *s)
{
	set(s, strlen(s));
}
