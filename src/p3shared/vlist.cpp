// Doubly linked lists: vptrlist_t (nodes hold a pointer), vdatalist_t (nodes are followed by their data).
// header.next is the first node, header.prev the last one.
#define P3_API __declspec(dllexport)
#include <malloc.h>
#include "p3/p3_containers.h"

void vptrlist_t::init_mm(unsigned int n, bmem_manager *mm)
{
	LIST_CHECK();
	imem = mm;
	init_mm_only(n, mm);
}

vptrlist_t::node_t *vptrlist_t::insert(void *ptr)
{
	node_t *n = (node_t *)imem->alloc();
	count++;
	n->next = header.next;
	if (n->next)
		n->next->prev = n;
	else {
		LIST_CHECK();
		header.prev = n;
	}
	n->prev = NULL;
	header.next = n;
	n->ptr = ptr;
	return n;
}

vptrlist_t::node_t *vptrlist_t::insert(node_t *pos, void *ptr)
{
	node_t *n;
	if (!pos)
		return append(ptr);
	if (!pos->prev)
		return insert(ptr);
	n = (node_t *)imem->alloc();
	count++;
	n->prev = pos->prev;
	n->next = pos;
	n->prev->next = n;
	pos->prev = n;
	n->ptr = ptr;
	return n;
}

vptrlist_t::node_t *vptrlist_t::append(void *ptr)
{
	node_t *n = (node_t *)imem->alloc();
	count++;
	n->prev = header.prev;
	if (n->prev)
		n->prev->next = n;
	else {
		LIST_CHECK();
		header.next = n;
	}
	n->next = NULL;
	header.prev = n;
	n->ptr = ptr;
	return n;
}

vptrlist_t::node_t *vptrlist_t::append(node_t *pos, void *ptr)
{
	node_t *n;
	if (!pos)
		return insert(ptr);
	if (!pos->next)
		return append(ptr);
	n = (node_t *)imem->alloc();
	count++;
	n->next = pos->next;
	n->prev = pos;
	n->next->prev = n;
	pos->next = n;
	n->ptr = ptr;
	return n;
}

void vptrlist_t::move_to_start(node_t *n)
{
	if (n == header.next)
		return;
	if (n->prev->next = n->next)
		n->next->prev = n->prev;
	else
		header.prev = n->prev;
	n->next = header.next;
	n->next->prev = n;
	n->prev = NULL;
	header.next = n;
}

void vptrlist_t::move_to_end(node_t *n)
{
	if (n == header.prev)
		return;
	if (n->next->prev = n->prev)
		n->prev->next = n->next;
	else
		header.next = n->next;
	n->prev = header.prev;
	n->prev->next = n;
	n->next = NULL;
	header.prev = n;
}

void *vptrlist_t::remove_first()
{
	node_t *n = header.next;
	void *ptr = n->ptr;
	header.next = n->next;
	if (header.next) {
		LIST_CHECK();
		header.next->prev = NULL;
	} else {
		LIST_CHECK();
		header.prev = NULL;
	}
	count--;
	imem->free(n);
	return ptr;
}

void vptrlist_t::remove_all()
{
	if (count) {
		node_t *next;
		for (node_t *n = header.next; n; n = next) {
			next = n->next;
			imem->free(n);
		}
		header.prev = NULL;
		header.next = NULL;
		count = 0;
	}
}

void *vptrlist_t::remove_last()
{
	node_t *n = header.prev;
	void *ptr = n->ptr;
	header.prev = n->prev;
	if (header.prev) {
		LIST_CHECK();
		header.prev->next = NULL;
	} else {
		LIST_CHECK();
		header.next = NULL;
	}
	count--;
	imem->free(n);
	return ptr;
}

void *vptrlist_t::remove_pos(node_t *n)
{
	void *ptr = n->ptr;
	if (n->prev) {
		if (n->prev->next = n->next)
			n->next->prev = n->prev;
		else {
			LIST_CHECK();
			header.prev = n->prev;
		}
	} else {
		LIST_CHECK();
		if (header.next = n->next)
			header.next->prev = NULL;
		else {
			LIST_CHECK();
			header.prev = NULL;
		}
	}
	count--;
	imem->free(n);
	return ptr;
}

vptrlist_t::node_t *vptrlist_t::find_ptr(const void *ptr, node_t *from)
{
	node_t *n;
	for (n = from ? from : header.next; n->ptr != ptr; n = n->next)
		;
	return n;
}

vptrlist_t::node_t *vptrlist_t::find_ptr_try(const void *ptr, node_t *from)
{
	node_t *n;
	for (n = from ? from : header.next; n && n->ptr != ptr; n = n->next)
		;
	return n;
}

// Moves all nodes of l to the start of this list.
void vptrlist_t::minsert_all(vptrlist_t *l)
{
	node_t *last = l->header.prev;
	if (!last)
		return;
	if (last->next = header.next)
		last->next->prev = last;
	else
		header.prev = last;
	node_t *first = l->header.next;
	l->header.prev = NULL;
	l->header.next = NULL;
	count += l->count;
	l->count = 0;
	LIST_CHECK();
	header.next = first;
}

// Moves all nodes of l to the end of this list.
void vptrlist_t::mappend_all(vptrlist_t *l)
{
	node_t *first = l->header.next;
	if (!first)
		return;
	if (first->prev = header.prev)
		first->prev->next = first;
	else
		header.next = first;
	node_t *last = l->header.prev;
	l->header.next = NULL;
	l->header.prev = NULL;
	count += l->count;
	l->count = 0;
	LIST_CHECK();
	header.prev = last;
}

void vptrlist_t::sort(int (__cdecl *cmp)(const void *, const void *))
{
	unsigned int i = get_count();
	node_t **nodes = (node_t **)_alloca(i * sizeof(node_t *));
	void **ptrs = (void **)nodes;
	node_t *n = header.prev;
	while (i--) {
		nodes[i] = n;
		n = n->prev;
	}
	i = get_count();
	qsort(nodes, i, sizeof(node_t *), cmp);
	while (i--)
		ptrs[i] = nodes[i]->ptr;
	i = get_count();
	n = header.prev;
	while (i--) {
		n->ptr = ptrs[i];
		n = n->prev;
	}
}

void vdatalist_t::init_mm(unsigned int size, unsigned int n, bmem_manager *mm)
{
	LIST_CHECK();
	imem = mm;
	init_mm_only(size, n, mm);
}

vdatalist_t::node_t *vdatalist_t::insert()
{
	node_t *n = (node_t *)imem->alloc();
	count++;
	n->next = header.next;
	if (n->next)
		n->next->prev = n;
	else {
		LIST_CHECK();
		header.prev = n;
	}
	n->prev = NULL;
	header.next = n;
	return n;
}

vdatalist_t::node_t *vdatalist_t::insert(node_t *pos)
{
	node_t *n;
	if (!pos)
		return append();
	if (!pos->prev)
		return insert();
	n = (node_t *)imem->alloc();
	count++;
	n->prev = pos->prev;
	n->next = pos;
	n->prev->next = n;
	pos->prev = n;
	return n;
}

vdatalist_t::node_t *vdatalist_t::append()
{
	node_t *n = (node_t *)imem->alloc();
	count++;
	n->prev = header.prev;
	if (n->prev)
		n->prev->next = n;
	else {
		LIST_CHECK();
		header.next = n;
	}
	n->next = NULL;
	header.prev = n;
	return n;
}

vdatalist_t::node_t *vdatalist_t::append(node_t *pos)
{
	node_t *n;
	if (!pos)
		return insert();
	if (!pos->next)
		return append();
	n = (node_t *)imem->alloc();
	count++;
	n->next = pos->next;
	n->prev = pos;
	n->next->prev = n;
	pos->next = n;
	return n;
}

vdatalist_t::node_t *vdatalist_t::find_data(const void *data)
{
	node_t *n;
	for (n = header.next; get_data(n) != data; n = n->next)
		;
	return n;
}

vdatalist_t::node_t *vdatalist_t::find_data_try(const void *data)
{
	node_t *n;
	for (n = header.next; n && get_data(n) != data; n = n->next)
		;
	return n;
}

void vdatalist_t::move_to_start(node_t *n)
{
	if (n == header.next)
		return;
	if (n->prev->next = n->next)
		n->next->prev = n->prev;
	else
		header.prev = n->prev;
	n->next = header.next;
	n->next->prev = n;
	n->prev = NULL;
	header.next = n;
}

void vdatalist_t::move_to_end(node_t *n)
{
	if (n == header.prev)
		return;
	if (n->next->prev = n->prev)
		n->prev->next = n->next;
	else
		header.next = n->next;
	n->prev = header.prev;
	n->prev->next = n;
	n->next = NULL;
	header.prev = n;
}

void vdatalist_t::remove_first()
{
	node_t *n = header.next;
	header.next = n->next;
	if (header.next) {
		LIST_CHECK();
		header.next->prev = NULL;
	} else {
		LIST_CHECK();
		header.prev = NULL;
	}
	count--;
	imem->free(n);
}

void vdatalist_t::remove_last()
{
	node_t *n = header.prev;
	header.prev = n->prev;
	if (header.prev) {
		LIST_CHECK();
		header.prev->next = NULL;
	} else {
		LIST_CHECK();
		header.next = NULL;
	}
	count--;
	imem->free(n);
}

void vdatalist_t::remove_all()
{
	if (count) {
		node_t *next;
		for (node_t *n = header.next; n; n = next) {
			next = n->next;
			imem->free(n);
		}
		header.prev = NULL;
		header.next = NULL;
		count = 0;
	}
}

void vdatalist_t::remove_pos(node_t *n)
{
	if (n->prev) {
		if (n->prev->next = n->next)
			n->next->prev = n->prev;
		else {
			LIST_CHECK();
			header.prev = n->prev;
		}
	} else {
		LIST_CHECK();
		if (header.next = n->next)
			header.next->prev = NULL;
		else {
			LIST_CHECK();
			header.prev = NULL;
		}
	}
	count--;
	imem->free(n);
}

// The t* functions only link and unlink nodes: they neither allocate nor free them.
void vdatalist_t::tremove_pos(node_t *n)
{
	if (n->prev) {
		if (n->prev->next = n->next)
			n->next->prev = n->prev;
		else {
			LIST_CHECK();
			header.prev = n->prev;
		}
	} else {
		LIST_CHECK();
		if (header.next = n->next)
			header.next->prev = NULL;
		else {
			LIST_CHECK();
			header.prev = NULL;
		}
	}
	count--;
}

vdatalist_t::node_t *vdatalist_t::tremove_first()
{
	node_t *n = header.next;
	header.next = n->next;
	if (header.next)
		header.next->prev = NULL;
	else
		header.prev = NULL;
	count--;
	return n;
}

vdatalist_t::node_t *vdatalist_t::tremove_last()
{
	node_t *n = header.prev;
	header.prev = n->prev;
	if (header.prev)
		header.prev->next = NULL;
	else
		header.next = NULL;
	count--;
	return n;
}

void vdatalist_t::tinsert(node_t *n)
{
	count++;
	n->next = header.next;
	if (n->next)
		n->next->prev = n;
	else {
		LIST_CHECK();
		header.prev = n;
	}
	n->prev = NULL;
	header.next = n;
}

void vdatalist_t::tinsert(node_t *pos, node_t *n)
{
	if (!pos)
		tappend(n);
	else if (!pos->prev)
		tinsert(n);
	else {
		count++;
		n->prev = pos->prev;
		n->next = pos;
		n->prev->next = n;
		pos->prev = n;
	}
}

void vdatalist_t::tappend(node_t *n)
{
	count++;
	n->prev = header.prev;
	if (n->prev)
		n->prev->next = n;
	else {
		LIST_CHECK();
		header.next = n;
	}
	n->next = NULL;
	header.prev = n;
}

void vdatalist_t::tappend(node_t *pos, node_t *n)
{
	if (!pos)
		tinsert(n);
	else if (!pos->next)
		tappend(n);
	else {
		count++;
		n->next = pos->next;
		n->prev = pos;
		n->next->prev = n;
		pos->next = n;
	}
}

void vdatalist_t::sort(int (__cdecl *cmp)(const void *, const void *))
{
	unsigned int n = get_count();
	node_t **nodes = (node_t **)_alloca(n * sizeof(node_t *));
	unsigned int i = n;
	while (i--)
		nodes[i] = tremove_last();
	qsort(nodes, n, sizeof(node_t *), cmp);
	i = n;
	while (i--)
		tinsert(nodes[i]);
}
