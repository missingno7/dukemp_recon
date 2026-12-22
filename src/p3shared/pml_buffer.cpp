// Buffer of display list items (pml_*). An item is followed by its text and by one byte with the size of both, for unget().
#define P3_API __declspec(dllexport)
#include "p3/p3_pml.h"
#include "p3/p3_math.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"

pml_buffer_t::pml_buffer_t(int n)
{
	buffer = NULL;
	size = 0;
	position = end = NULL;
	if (n) {
		buffer = (char *)mem_sys_alloc(n);
		size = n;
		end = position = buffer;
	}
	pushed = false;
	count = 0;
}

pml_buffer_t::~pml_buffer_t()
{
	if (buffer) {
		mem_sys_free(buffer);
		buffer = NULL;
	}
}

pml_item_t *pml_buffer_t::get()
{
	pml_item_t *item = NULL;
	if (position < end) {
		item = (pml_item_t *)position;
		position += sizeof(pml_item_t) + item->length + 1;
	}
	return item;
}

pml_item_t *pml_buffer_t::unget()
{
	pml_item_t *item = NULL;
	if (position && position >= buffer) {
		position--;
		position -= *position;
		item = (pml_item_t *)position;
	}
	return item;
}

void pml_buffer_t::set_position(int from, char *p)
{
	switch (from) {
	case 0:
		position = buffer;
		break;
	case 1:
		position = end;
		break;
	case 2:
		position = p ? p : buffer;
		break;
	}
}

pml_item_t *pml_buffer_t::insert(unsigned char length)
{
	int total = sizeof(pml_item_t) + length;
	pml_item_t *item = NULL;
	if (end + total + 1 <= buffer + size) {
		item = (pml_item_t *)end;
		item->length = length;
		end += total;
		*end = total;
		end++;
		position = end;
		count++;
	}
	return item;
}

void pml_buffer_t::copy_from(const pml_buffer_t *other)
{
	int n = other->end - other->buffer;
	char *p;
	if (n > size) {
		p = buffer = (char *)mem_sys_realloc(buffer, n);
		size = n;
	} else
		p = buffer;
	position = p;
	end = p + n;
	mm_memcpy(buffer, other->buffer, n);
	count = other->count;
}

void pml_buffer_t::append_from(const pml_buffer_t *other)
{
	int n = other->end - other->buffer;
	int used = end - buffer;
	int total = used + n;
	if (total > size) {
		if (buffer) {
			int offset = position - buffer;
			int old_offset = 0;
			int old_used = 0;
			if (pushed) {
				old_offset = old_position - buffer;
				old_used = old_end - buffer;
			}
			buffer = (char *)mem_sys_realloc(buffer, total);
			end = buffer + used;
			position = buffer + offset;
			if (pushed) {
				old_position = buffer + old_offset;
				old_end = buffer + old_used;
			}
		} else {
			buffer = (char *)mem_sys_alloc(total);
			end = position = buffer;
		}
		size = total;
	}
	mm_memcpy(end, other->buffer, n);
	end += n;
	count += other->count;
}

void pml_buffer_t::reset()
{
	count = 0;
	end = position = buffer;
}

void pml_buffer_t::push_state()
{
	pushed = true;
	old_position = position;
	old_end = end;
}

void pml_buffer_t::pop_state()
{
	if (pushed) {
		pushed = false;
		position = old_position;
		end = old_end;
	}
}

// The y axis points up: t is the larger one.
void pml_buffer_t::get_bounds(rect_t *bounds)
{
	bool first = true;
	char *old = position;
	bounds->l = bounds->r = bounds->t = bounds->b = 0.0f;
	pml_item_t *item;
	while ((item = get()) != NULL) {
		if (first) {
			*bounds = item->bounds;
			first = false;
		} else {
			rect_t *r = &item->bounds;
			bounds->l = V_MIN(bounds->l, r->l);
			bounds->b = V_MIN(bounds->b, r->b);
			bounds->r = V_MAX(bounds->r, r->r);
			bounds->t = V_MAX(bounds->t, r->t);
		}
	}
	set_position(2, old);
}

void pml_buffer_t::offset(float x, float y)
{
	char *old = position;
	pml_item_t *item;
	while ((item = get()) != NULL) {
		item->bounds.l += x;
		item->bounds.r += x;
		item->bounds.t += y;
		item->bounds.b += y;
	}
	set_position(2, old);
}
