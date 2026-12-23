// Allocator of small integer ids with a data pointer. A free entry stores its id as -1 - id.
#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/if_mm.h"
#include <stddef.h>

id_sys_t::id_sys_t()
{
	nodes = NULL;
	last = NULL;
	first = NULL;
	count = 0;
	fifo = false;
}

id_sys_t::~id_sys_t()
{
	mem_sys_free(nodes);
}

void id_sys_t::insert_free(node_t *n)
{
	if (fifo) {
		n->prev = last;
		if (n->prev) {
			n->next = NULL;
			last->next = n;
			last = n;
		} else {
			first = n;
			last = n;
			n->next = NULL;
			n->prev = NULL;
		}
	} else {
		n->next = first;
		if (n->next) {
			n->prev = NULL;
			n->next->prev = n;
			first = n;
		} else {
			first = n;
			last = n;
			n->next = NULL;
			n->prev = NULL;
		}
	}
	n->id = -1 - n->id;
	n->data = NULL;
}

id_sys_t::node_t *id_sys_t::remove_free(node_t *n)
{
	if (n == first) {
		first = first->next;
		if (first)
			first->prev = NULL;
		else {
			V_ASSERT(n == last);  // condition ours
			last = NULL;
		}
	} else if (n == last) {
		last = last->prev;
		if (last)
			last->next = NULL;
	} else {
		if (n->prev)
			n->prev->next = n->next;
		if (n->next)
			n->next->prev = n->prev;
	}
	n->prev = NULL;
	n->next = NULL;
	n->id = -1 - n->id;
	return n;
}

void id_sys_t::grow(int n)
{
	node_t *p = (node_t *)mem_sys_realloc(nodes, n * sizeof(node_t));
	int delta = (char *)p - (char *)nodes;
	int i;
	nodes = p;
	for (i = 0; i < count; i++, p++) {
		if (p->prev)
			p->prev = (node_t *)((char *)p->prev + delta);
		if (p->next)
			p->next = (node_t *)((char *)p->next + delta);
	}
	if (first)
		first = (node_t *)((char *)first + delta);
	if (last)
		last = (node_t *)((char *)last + delta);
	p = &nodes[n - 1];
	for (i = n - 1; i >= count; i--, p--) {
		p->id = i;
		p->data = NULL;
		p->reserved = false;
		insert_free(p);
	}
	count = n;
}

int id_sys_t::get(int id)
{
	node_t *n;
	if (id < 0) {
		for (n = first; n; n = n->next)
			if (!n->reserved)
				goto found;
		grow(count + 256);
		for (n = first; n; n = n->next)
			if (!n->reserved)
				goto found;
	} else {
		if (id + 1 > count)
			grow((id + 256) & ~255);
		n = &nodes[id];
	}
found:
	return remove_free(n)->id;
}

void id_sys_t::release(int id)
{
	insert_free(&nodes[id]);
}

void id_sys_t::set_data(int id, void *data)
{
	nodes[id].data = data;
}

void id_sys_t::reserve(int id, bool reserved)
{
	if (id + 1 > count)
		grow((id + 256) & ~255);
	nodes[id].reserved = reserved;
}

void *id_sys_t::get_data(int id)
{
	node_t *n = &nodes[id];
	return n->id >= 0 ? n->data : NULL;
}

void id_sys_t::set_fifo(bool f)
{
	fifo = f;
}
