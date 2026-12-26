// Memory manager: cached items, their LRU lists and the block allocator behind them.
// File name: ours. Class, member and method names: pmd.dll debug information; citem_gen_*: export table.
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "prism3d/mem_inl.h"
#include "p3/if_ci.h"
#include "p3/p3_system.h"

// List handling. The macros and their names are ours; every list operation of this file expands to the same code.
#define LIST_INSERT(list, item, link) { \
	if (((item)->link.next = (list)) != 0) \
		(list)->link.prev = (item); \
	(item)->link.prev = 0; \
	(list) = (item); }

#define LIST_REMOVE(list, item, link) { \
	if ((list) == (item)) { \
		if (((list) = (item)->link.next) != 0) \
			(list)->link.prev = 0; \
	} else { \
		(item)->link.prev->link.next = (item)->link.next; \
		if ((item)->link.prev->link.next) \
			(item)->link.prev->link.next->link.prev = (item)->link.prev; \
	} }

void *citem_gen_mem_load(c_item_t *item)
{
	char *mem = (char *)item->parent->get_mem();

	if (!mem)
		return 0;
	mem += item->mem_offset;
	item->mem_data = mem;
	if (item->parent->first_child != item && !(item->group.prev->flags & CI_MEM)) {
		item->group.prev->group.next = item->group.next;
		if (item->group.prev->group.next)
			item->group.next->group.prev = item->group.prev;
		(item->group.next = item->parent->first_child)->group.prev = item;
		item->group.prev = 0;
		item->parent->first_child = item;
	}
	item->flags |= CI_MEM;
	return mem;
}

void citem_gen_mem_free(c_item_t *item)
{
	if (item->parent) {
		item->mem_offset -= (unsigned long)item->parent->mem_data;
		item->flags &= ~CI_MEM;
	} else {
		c_item_t *child = item->first_child;
		while (child && (child->flags & CI_MEM)) {
			c_item_t *next = child->group.next;
			child->ci_ops->free(child);
			child = next;
		}
		if (item->flags & CI_MLRU)
			item->mlru_remove();
		item->manager->free_im(item);
		item->flags &= ~CI_MEM;
		item->mem_data = 0;
	}
}

void citem_gen_mem_move(c_item_t *item, void *mem)
{
	c_item_t *child;
	int delta = (char *)mem - (char *)item->mem_data;

	for (child = item->first_child; child && (child->flags & CI_MEM); child = child->group.next)
		child->mem_offset += delta;
	mm_memcpy(mem, item->mem_data, item->size);
	item->mem_data = mem;
}

void citem_gen_hw_load(c_item_t *item)
{
	item->flags |= CI_HW;
	item->hwlru_add();
}

void citem_gen_hw_free(c_item_t *item)
{
	item->flags &= ~CI_HW;
	item->hwlru_remove();
	item->hw_data = 0;
}

void citem_gen_destroy(c_item_t *item)
{
	c_item_t *child;

	while ((child = item->first_child) != 0) {
		child->manager->item_remove_child(child);
		child->flags &= ~CI_NOMLRU;
	}
	if (item->parent) {
		item->manager->item_remove_child(item);
		item->flags &= ~CI_NOMLRU;
	}
}

// Operations of an item that no loader has claimed. (name ours)
static c_item_ops citem_gen_ops = {
	citem_gen_mem_load, citem_gen_mem_free, citem_gen_mem_move, citem_gen_hw_load, citem_gen_hw_free, citem_gen_destroy, -1, 0
};

// Back to the state of an unused item. An anonymous item has no room for a name.
void c_item_t::clean()
{
	flags &= CI_ANON;
	if (!(flags & CI_ANON))
		name[0] = 0;
	mem_data = 0;
	hw_data = 0;
	size = 0;
	refs = 0;
	locked = 0;
	fixed = 0;
	hw_refs = 0;
	prio = 0;
	atime = 0;
	ci_ops = &citem_gen_ops;
	first_child = 0;
	parent = 0;
	im_data = 0;
}

int c_item_t::set_name(const char *s)
{
	int len = strlen(s);

	if ((unsigned int)len >= sizeof(name))
		return -1;
	memcpy(name, s, len + 1);
	name_hash = memory_manager::hash_name(name, len);
	return 0;
}

int c_item_t::set_name_inval(const char *s)
{
	int len = strlen(s);

	if ((unsigned int)len >= sizeof(name))
		return -1;
	memcpy(name, s, len + 1);
	name_hash = memory_manager::hash_name(name, len) + 1;
	return 0;
}

void c_item_t::free_and_destroy()
{
	if (flags & CI_HW)
		ci_ops->hw_free(this);
	if (flags & CI_MEM)
		ci_ops->free(this);
	manager->release_item(this);
}

void c_item_t::pre_free_and_destroy()
{
	if (!parent && ((flags & CI_DESTROY) || !(flags & (CI_MEM | CI_HW))))
		free_and_destroy();
}

void c_item_t::hwlru_add()
{
	memory_manager::lru_data *lru = &manager->hw_types[ci_ops->hw_type]->lru;

	if (lru->first)
		lru->first->hw_lru.prev = this;
	else
		lru->last = this;
	hw_lru.next = lru->first;
	hw_lru.prev = 0;
	lru->first = this;
	flags |= CI_HWLRU;
}

void c_item_t::hwlru_remove()
{
	memory_manager::lru_data *lru = &manager->hw_types[ci_ops->hw_type]->lru;

	if (this == lru->first) {
		if (this == lru->last)
			lru->last = 0;
		lru->first = hw_lru.next;
	} else if (this == lru->last) {
		(lru->last = hw_lru.prev)->hw_lru.next = 0;
	} else {
		hw_lru.next->hw_lru.prev = hw_lru.prev;
		hw_lru.prev->hw_lru.next = hw_lru.next;
	}
	flags &= ~CI_HWLRU;
}

void c_item_t::hwlru_move_to_start()
{
	memory_manager::lru_data *lru = &manager->hw_types[ci_ops->hw_type]->lru;

	if (lru->first == this)
		return;
	if (lru->last == this) {
		(lru->last = hw_lru.prev)->hw_lru.next = 0;
	} else {
		hw_lru.next->hw_lru.prev = hw_lru.prev;
		hw_lru.prev->hw_lru.next = hw_lru.next;
	}
	lru->first->hw_lru.prev = this;
	hw_lru.next = lru->first;
	hw_lru.prev = 0;
	lru->first = this;
}

void c_item_t::mlru_add()
{
	memory_manager::lru_data *lru = &manager->mem_lru;

	if (lru->first)
		lru->first->m_lru.prev = this;
	else
		lru->last = this;
	m_lru.next = lru->first;
	m_lru.prev = 0;
	lru->first = this;
	flags |= CI_MLRU;
}

void c_item_t::mlru_remove()
{
	memory_manager::lru_data *lru = &manager->mem_lru;

	if (this == lru->first) {
		lru->first = m_lru.next;
		if (lru->first)
			lru->first->m_lru.prev = 0;
		else
			lru->last = 0;
	} else if (this == lru->last) {
		(lru->last = m_lru.prev)->m_lru.next = 0;
	} else {
		m_lru.next->m_lru.prev = m_lru.prev;
		m_lru.prev->m_lru.next = m_lru.next;
	}
	flags &= ~CI_MLRU;
}

void c_item_t::mlru_move_to_start()
{
	memory_manager::lru_data *lru;

	if (!(flags & CI_MLRU))
		return;
	lru = &manager->mem_lru;
	if (lru->first == this)
		return;
	if (lru->last == this) {
		(lru->last = m_lru.prev)->m_lru.next = 0;
	} else {
		m_lru.next->m_lru.prev = m_lru.prev;
		m_lru.prev->m_lru.next = m_lru.next;
	}
	lru->first->m_lru.prev = this;
	m_lru.next = lru->first;
	m_lru.prev = 0;
	lru->first = this;
}

unsigned short memory_manager::hash_name(const char *s, int len)
{
	unsigned int hash = 0;

	if (len < 0)
		len = strlen(s);
	for (; len > 0; s++, len--) {
		hash = hash * 29 + *s;
		hash = ((hash >> 16) + hash) & 0xffff;
	}
	return hash;
}

memory_manager::memory_manager()
{
	loaders = 0;
	num_loaders = 0;
	nlp_loaders = 0;
	memories = 0;
	num_mems = 0;
	citems = 0;
	num_citas = 0;
	f_unused = 0;
	f_anunused = 0;
	f_alloc = 0;
	f_mfree = 0;
	f_precache = 0;
	f_freemem = 0;
	mem_lru.first = 0;
	mem_lru.last = 0;
	hw_types = 0;
	num_hwtypes = 0;
	ticker = 0;
	mal_allocated = 0;
	mal_freed = 0;
	mci_allocated = 0;
	mci_freed = 0;
	mst_allocated = 0;
	mst_freed = 0;
}

memory_manager::~memory_manager()
{
	while ((int)--num_citas >= 0)
		mem_sys_free(citems[num_citas]);
	mem_sys_free(citems);
	mem_sys_free(loaders + nlp_loaders);
	mem_sys_free(memories);
	if (hw_types)
		mem_sys_free(hw_types);
}

void memory_manager::tick()
{
	ticker++;
}

// Loaders are asked in the order 0, 1, 2, ..., then the low priority ones -1, -2, ...
int memory_manager::register_loader(void *loader, c_item_t *(*createfunc)(void *, memory_manager *, const char *), unsigned char low_prio)
{
	int i;

	if (low_prio) {
		for (i = -1; i >= nlp_loaders; i--)
			if (!loaders[i])
				break;
		if (i < nlp_loaders) {
			loaders = (loader_info **)mem_sys_realloc(loaders + nlp_loaders, (num_loaders - nlp_loaders + 1) * sizeof(loader_info *)) - nlp_loaders + 1;
			for (i = num_loaders - 1; i >= nlp_loaders; i--)
				loaders[i] = loaders[i - 1];
			nlp_loaders--;
		}
	} else {
		for (i = 0; i < num_loaders; i++)
			if (!loaders[i])
				break;
		if (i == num_loaders) {
			num_loaders++;
			loaders = (loader_info **)mem_sys_realloc(loaders + nlp_loaders, (num_loaders - nlp_loaders) * sizeof(loader_info *)) - nlp_loaders;
		}
	}
	loaders[i] = (loader_info *)mem_sys_alloc(sizeof(loader_info));
	loaders[i]->loader = loader;
	loaders[i]->createfunc = createfunc;
	return i;
}

void memory_manager::unregister_loader(int id)
{
	mem_sys_free(loaders[id]);
	loaders[id] = 0;
}

#define BLOCK_HEADER (sizeof(mem_block) - 2 * sizeof(mem_block *))  // prev, next, size, owner
#define BLOCK_USED 1

int memory_manager::add_mem_pool(void *mem, unsigned int size)
{
	mem_block *b = (mem_block *)mem;
	unsigned int i;

	size &= ~3;
	b->size = size - BLOCK_HEADER;
	for (i = 0; i < num_mems; i++)
		if (!memories[i])
			break;
	if (i == num_mems) {
		num_mems++;
		memories = (mem_pool **)mem_sys_realloc(memories, num_mems * sizeof(mem_pool *));
	}
	memories[i] = (mem_pool *)mem_sys_alloc(sizeof(mem_pool));
	memories[i]->mem = mem;
	memories[i]->amem = b;
	memories[i]->size = size;
	memories[i]->asize = b->size + BLOCK_HEADER;
	b->prev = 0;
	b->next = 0;
	insert_free_mb(b);
	return i;
}

void *memory_manager::remove_mem_pool(int id)
{
	mem_block *b = (mem_block *)memories[id]->mem;

	if (!(b->size & BLOCK_USED) && !b->next) {
		mem_sys_free(memories[id]);
		memories[id] = 0;
		return b;
	}
	log_dump(0);
	return 0;
}

int memory_manager::register_hwtype(const char *name, int id)
{
	unsigned int idx = num_hwtypes;

	if (strlen(name) >= sizeof(hw_types[0]->name))
		return -1;
	if (id >= 0) {
		idx = id;
	} else {
		for (unsigned int i = 0; i < num_hwtypes; i++) {
			if (!hw_types[i]) {
				if (i < idx)
					idx = i;
			} else if (!strcmp(hw_types[i]->name, name)) {
				hw_types[i]->refs++;
				return i;
			}
		}
	}
	if (idx >= num_hwtypes) {
		hw_types = (hw_type_data **)mem_sys_realloc(hw_types, (idx + 1) * sizeof(hw_type_data *));
		while (num_hwtypes < idx)
			hw_types[num_hwtypes++] = 0;
		num_hwtypes++;
	}
	hw_types[idx] = (hw_type_data *)mem_sys_alloc(sizeof(hw_type_data));
	strcpy(hw_types[idx]->name, name);
	hw_types[idx]->refs = 1;
	hw_types[idx]->lru.first = 0;
	hw_types[idx]->lru.last = 0;
	return idx;
}

int memory_manager::unregister_hwtype(int id)
{
	hw_types[id]->refs--;
	if (hw_types[id]->refs == 0) {
		mem_sys_free(hw_types[id]);
		hw_types[id] = 0;
		return 0;
	}
	return hw_types[id]->refs;
}

void memory_manager::item_precache_remove(c_item_t *item)
{
	LIST_REMOVE(f_precache, item, group);
	item->flags &= ~CI_PRECACHE;
	LIST_INSERT(f_mfree, item, group);
}

c_item_t *memory_manager::get_resource_fld(const char *name, void *loader, c_item_t *(*createfunc)(void *, memory_manager *, const char *))
{
	unsigned int len = strlen(name);
	unsigned short hash;
	char mid;
	c_item_t *item;
	int i;

	if (len >= sizeof(item->name))
		return 0;
	hash = hash_name(name, len);
	unsigned int half = len / 2;
	mid = name[half];
	for (unsigned int n = 0; n < num_citas; n++) {
		if (!(citems[n]->flags & CI_ANON)) {
			for (i = 0; i < SECLEVEL_AR_SIZE; i++) {
				item = citems[n] + i;
				const char *s = item->name;
				if (hash == item->name_hash && mid == s[half] && s[len] == 0
					&& (item->flags & CI_USED) && !memcmp(name, s, len)) {
					citems[n][i].refs++;
					return &citems[n][i];
				}
			}
		}
	}
	if (createfunc)
		return createfunc(loader, this, name);
	for (i = 0; i < num_loaders; i++) {
		if (loaders[i]) {
			item = loaders[i]->createfunc(loaders[i]->loader, this, name);
			if (item)
				return item;
		}
	}
	for (i = -1; i >= nlp_loaders; i--) {
		if (loaders[i]) {
			item = loaders[i]->createfunc(loaders[i]->loader, this, name);
			if (item)
				return item;
		}
	}
	return 0;
}

// The free list is sorted by size, largest first; blocks of one size hang on the first of them.
void memory_manager::insert_free_mb(mem_block *b)
{
	mem_block *p;

	if (!f_freemem) {
		f_freemem = b;
		b->f.nexts = 0;
		b->f.prevs = 0;
		b->f.firstsame = 0;
		return;
	}
	if (f_freemem->size < b->size) {
		f_freemem->f.prevs = b;
		b->f.nexts = f_freemem;
		b->f.prevs = 0;
		b->f.firstsame = 0;
		f_freemem = b;
		return;
	}
	p = f_freemem;
	while (p->f.nexts && p->f.nexts->size >= b->size)
		p = p->f.nexts;
	if (p->size > b->size) {
		b->f.nexts = p->f.nexts;
		if (b->f.nexts)
			b->f.nexts->f.prevs = b;
		b->f.prevs = p;
		p->f.nexts = b;
		b->f.firstsame = 0;
	} else {
		b->f.prevs = p;
		b->f.nexts = p->f.firstsame;
		if (b->f.nexts)
			b->f.nexts->f.prevs = b;
		p->f.firstsame = b;
		b->f.firstsame = 0;
	}
}

// A block of the same size hangs either behind its predecessor or below the first block of its size.
#define SAME_UNLINK(b) \
	do { \
		if ((b)->f.prevs->f.nexts == (b)) \
			(b)->f.prevs->f.nexts = (b)->f.nexts; \
		else \
			(b)->f.prevs->f.firstsame = (b)->f.nexts; \
		if ((b)->f.nexts) \
			(b)->f.nexts->f.prevs = (b)->f.prevs; \
	} while (0)

void *memory_manager::alloc_mem(unsigned int size, c_item_t *item)
{
	mem_block *b, *n;

	if (size < 2 * sizeof(mem_block *))	// a free block keeps nexts and firstsame there
		size = 2 * sizeof(mem_block *);
	size = (size + 3) & ~3;
	if (!f_freemem)
		mlru_free_last();
	while (f_freemem->size < size)
		if (mlru_free_last() < 0)
			break;
	if (f_freemem->size < size)
		defragment(size);
	for (b = f_freemem; b->f.nexts && b->f.nexts->size >= size; b = b->f.nexts)
		;
	if (b->f.firstsame) {
		n = b->f.firstsame;
		b->f.firstsame = n->f.nexts;
		if (b->f.firstsame)
			b->f.firstsame->f.prevs = b;
		b = n;
	} else if (f_freemem == b) {
		if ((f_freemem = f_freemem->f.nexts) != 0)
			f_freemem->f.prevs = 0;
	} else {
		b->f.prevs->f.nexts = b->f.nexts;
		if (b->f.prevs->f.nexts)
			b->f.nexts->f.prevs = b->f.prevs;
	}
	if (b->size - size >= sizeof(mem_block)) {
		if (!item) {
			n = b;
			b = (mem_block *)((char *)b + (b->size - size));
			n->size = (char *)b - (char *)n - BLOCK_HEADER;
			b->next = n->next;
			if (b->next)
				b->next->prev = b;
			b->prev = n;
			n->next = b;
		} else {
			n = (mem_block *)((char *)b + size + BLOCK_HEADER);
			n->size = b->size - size - BLOCK_HEADER;
			n->next = b->next;
			if (n->next)
				n->next->prev = n;
			n->prev = b;
			b->next = n;
		}
		insert_free_mb(n);
	} else if (!b->next)
		size = b->size;
	b->size = size | BLOCK_USED;
	b->u.item = item;
	mal_allocated += size;
	return (char *)b + BLOCK_HEADER;
}

void memory_manager::sremove_free_mb(mem_block *b)
{
	if (b->f.firstsame) {
		mem_block *n = b->f.firstsame;
		n->f.firstsame = n->f.nexts;
		n->f.nexts = b->f.nexts;
		if (n->f.nexts)
			n->f.nexts->f.prevs = n;
		n->f.prevs = b->f.prevs;
		if (n->f.prevs)
			n->f.prevs->f.nexts = n;
		else
			f_freemem = n;
	} else if (b == f_freemem) {
		f_freemem = b->f.nexts;
		if (f_freemem)
			f_freemem->f.prevs = 0;
	} else
		SAME_UNLINK(b);
}

void memory_manager::free_mem(void *mem)
{
	mem_block *b = (mem_block *)((char *)mem - BLOCK_HEADER);
	mem_block *prev, *next;

	b->size &= ~BLOCK_USED;
	mal_freed -= b->size;
	prev = b->prev;
	if (prev && !(prev->size & BLOCK_USED) && b->next && !(b->next->size & BLOCK_USED)) {
		next = b->next;
		sremove_free_mb(prev);
		sremove_free_mb(next);
		prev->size = next->size - (unsigned int)prev + (unsigned int)next;
		prev->next = next->next;
		if (prev->next)
			prev->next->prev = prev;
		insert_free_mb(prev);
	} else if (prev && !(prev->size & BLOCK_USED)) {
		sremove_free_mb(prev);
		prev->size = b->size - (unsigned int)prev + (unsigned int)b;
		prev->next = b->next;
		if (prev->next)
			prev->next->prev = prev;
		insert_free_mb(prev);
	} else if (b->next && !(b->next->size & BLOCK_USED)) {
		next = b->next;
		sremove_free_mb(next);
		b->size = next->size - (unsigned int)b + (unsigned int)next;
		b->next = next->next;
		if (b->next)
			b->next->prev = b;
		insert_free_mb(b);
	} else {
		if (prev) {
			mem_block *n = (mem_block *)((char *)prev + prev->size + BLOCK_HEADER - 1);
			if (n < b) {
				n->prev = b->prev;
				n->next = b->next;
				n->prev->next = n;
				if (n->next)
					n->next->prev = n;
				else
					n->size = b->size - (unsigned int)n + (unsigned int)b;
				b = n;
			}
		}
		if (b->next)
			b->size = (char *)b->next - (char *)b - BLOCK_HEADER;
		insert_free_mb(b);
	}
}

void *memory_manager::alloc_im(c_item_t *item, unsigned int size)
{
	item->mem_data = alloc_mem(size, item);
	if (!item->mem_data)
		return 0;
	item->size = size;
	if (item->flags & CI_PRECACHE) {
		LIST_REMOVE(f_precache, item, group);
		item->flags &= ~CI_PRECACHE;
	} else {
		LIST_REMOVE(f_mfree, item, group);
	}
	LIST_INSERT(f_alloc, item, group);
	mci_allocated += size;
	if (item->atime == ticker)
		mst_allocated += size;
	item->atime = ticker;
	return item->mem_data;
}

void memory_manager::free_im(c_item_t *item)
{
	if (item->atime == ticker)
		mst_freed += item->size;
	mci_freed -= item->size;
	free_mem(item->mem_data);
	item->size = 0;
	item->mem_data = 0;
	LIST_REMOVE(f_alloc, item, group);
	LIST_INSERT(f_mfree, item, group);
	item->atime = ticker;
}

c_item_t *memory_manager::get_new_item()
{
	c_item_t *item;

	if (!f_unused) {
		citems = (c_item_t **)mem_sys_realloc(citems, (num_citas + 1) * sizeof(c_item_t *));
		citems[num_citas] = (c_item_t *)mem_sys_alloc(SECLEVEL_AR_SIZE * sizeof(c_item_t));
		for (int i = 0; i < SECLEVEL_AR_SIZE; i++) {
			item = &citems[num_citas][i];
			item->flags = 0;
			item->name_hash = (unsigned short)((unsigned long)citems[num_citas] + i);
			memset(item->name, 1, sizeof(item->name));
			item->clean();
			item->manager = this;
			item->index = (num_citas << 8) + i;
			item->group.prev = item - 1;
			item->group.next = item + 1;
		}
		citems[num_citas][0].group.prev = 0;
		citems[num_citas][SECLEVEL_AR_SIZE - 1].group.next = 0;
		f_unused = citems[num_citas];
		num_citas++;
	}
	item = f_unused;
	if ((f_unused = item->group.next) != 0)
		f_unused->group.prev = 0;
	if ((item->group.next = f_mfree) != 0)
		f_mfree->group.prev = item;
	f_mfree = item;
	item->flags |= CI_USED;
	item->refs = 1;
	return item;
}

// Anonymous items have no name: they are shorter and live in arrays of their own.
#define ANITEM_SIZE offsetof(c_item_t, name)

c_item_t *memory_manager::get_new_anitem()
{
	c_item_t *item;

	if (!f_anunused) {
		citems = (c_item_t **)mem_sys_realloc(citems, (num_citas + 1) * sizeof(c_item_t *));
		citems[num_citas] = (c_item_t *)mem_sys_alloc(SECLEVEL_AR_SIZE * ANITEM_SIZE);
		for (int i = 0; i < SECLEVEL_AR_SIZE; i++) {
			item = (c_item_t *)((char *)citems[num_citas] + i * ANITEM_SIZE);
			item->flags = CI_ANON;
			item->name_hash = (unsigned short)((unsigned long)citems[num_citas] + i);
			item->clean();
			item->manager = this;
			item->index = (num_citas << 8) + i;
			item->group.prev = (c_item_t *)((char *)item - ANITEM_SIZE);
			item->group.next = (c_item_t *)((char *)item + ANITEM_SIZE);
		}
		citems[num_citas][0].group.prev = 0;
		((c_item_t *)((char *)citems[num_citas] + (SECLEVEL_AR_SIZE - 1) * ANITEM_SIZE))->group.next = 0;
		f_anunused = citems[num_citas];
		num_citas++;
	}
	item = f_anunused;
	if ((f_anunused = item->group.next) != 0)
		f_anunused->group.prev = 0;
	if ((item->group.next = f_mfree) != 0)
		f_mfree->group.prev = item;
	f_mfree = item;
	item->flags |= CI_USED | CI_DESTROY;
	item->refs = 1;
	return item;
}

void memory_manager::release_item(c_item_t *item)
{
	item->ci_ops->destroy(item);
	if (item->flags & CI_PRECACHE) {
		LIST_REMOVE(f_precache, item, group);
		item->flags &= ~CI_PRECACHE;
	} else {
		LIST_REMOVE(f_mfree, item, group);
	}
	if (!(item->flags & CI_ANON)) {
		LIST_INSERT(f_unused, item, group);
	} else {
		LIST_INSERT(f_anunused, item, group);
	}
	item->clean();
}

// Visit every item. (macro ours)
#define FOR_ALL_ITEMS(item) \
	for (unsigned int n = 0; n < num_citas; n++) { \
		int item_size = (citems[n]->flags & CI_ANON) ? ANITEM_SIZE : sizeof(c_item_t); \
		c_item_t *item = citems[n]; \
		for (int i = 0; i < SECLEVEL_AR_SIZE; i++, item = (c_item_t *)((char *)item + item_size))
#define END_ALL_ITEMS }

void memory_manager::hw_free_unreferenced(int hw_type)
{
	FOR_ALL_ITEMS(item) {
		if ((item->flags & (CI_USED | CI_HW)) == (CI_USED | CI_HW) && item->refs == 0 && (hw_type == -1 || item->ci_ops->hw_type == hw_type))
			item->ci_ops->hw_free(item);
	} END_ALL_ITEMS
}

void memory_manager::mem_free_unreferenced(int hw_type)
{
	FOR_ALL_ITEMS(item) {
		if ((item->flags & (CI_USED | CI_MEM)) == (CI_USED | CI_MEM) && item->refs == 0 && (hw_type == -1 || item->ci_ops->hw_type == hw_type))
			item->ci_ops->free(item);
	} END_ALL_ITEMS
}

void memory_manager::hw_free_all(int hw_type)
{
	FOR_ALL_ITEMS(item) {
		if ((item->flags & (CI_USED | CI_HW)) == (CI_USED | CI_HW) && (hw_type == -1 || item->ci_ops->hw_type == hw_type) && item->hw_refs <= 0)
			item->ci_ops->hw_free(item);
	} END_ALL_ITEMS
}

void memory_manager::mem_free_all(int hw_type)
{
	FOR_ALL_ITEMS(item) {
		if ((item->flags & (CI_USED | CI_MEM)) == (CI_USED | CI_MEM) && !((item->fixed > 0 || item->locked > 0) && item->refs > 0)
			&& (hw_type == -1 || item->ci_ops->hw_type == hw_type))
			item->ci_ops->free(item);
	} END_ALL_ITEMS
}

unsigned int memory_manager::remove_unreferenced(int hw_type)
{
	unsigned int count = 0;

	FOR_ALL_ITEMS(item) {
		if ((hw_type == -1 || item->ci_ops->hw_type == hw_type) && (item->flags & CI_USED)) {
			if (item->refs == 0 && !(item->flags & (CI_MEM | CI_HW)))
				release_item(item);
			else
				count++;
		}
	} END_ALL_ITEMS
	return count;
}

void memory_manager::modify_flags(int hw_type, unsigned short set, unsigned short clear)
{
	FOR_ALL_ITEMS(item) {
		if ((hw_type == -1 || item->ci_ops->hw_type == hw_type) && (item->flags & CI_USED))
			item->flags = (item->flags & ~clear) | set;
	} END_ALL_ITEMS
}

void memory_manager::hw_free_unreferenced_ops(c_item_ops *ops)
{
	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && (item->flags & (CI_USED | CI_HW)) == (CI_USED | CI_HW) && item->refs <= 0)
			item->ci_ops->hw_free(item);
	} END_ALL_ITEMS
}

void memory_manager::hw_free_all_ops(c_item_ops *ops)
{
	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && item->hw_refs <= 0 && (item->flags & (CI_USED | CI_HW)) == (CI_USED | CI_HW))
			item->ci_ops->hw_free(item);
	} END_ALL_ITEMS
}

void memory_manager::mem_free_unreferenced_ops(c_item_ops *ops)
{
	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && (item->flags & (CI_USED | CI_MEM)) == (CI_USED | CI_MEM) && !((item->fixed > 0 || item->locked > 0) && item->refs > 0)
			&& item->refs <= 0)
			item->ci_ops->free(item);
	} END_ALL_ITEMS
}

void memory_manager::mem_free_all_ops(c_item_ops *ops)
{
	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && (item->flags & (CI_USED | CI_MEM)) == (CI_USED | CI_MEM) && item->fixed <= 0 && item->locked <= 0)
			item->ci_ops->free(item);
	} END_ALL_ITEMS
}

unsigned int memory_manager::remove_unreferenced_ops(c_item_ops *ops)
{
	unsigned int count = 0;

	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && (item->flags & CI_USED)) {
			if (item->refs == 0 && !(item->flags & (CI_MEM | CI_HW)))
				release_item(item);
			else
				count++;
		}
	} END_ALL_ITEMS
	return count;
}

void memory_manager::child_remove_ops(c_item_ops *ops)
{
	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && item->parent && (item->flags & CI_USED) && !(item->flags & (CI_MEM | CI_HW)))
			item_remove_child(item);
	} END_ALL_ITEMS
}

void memory_manager::modify_flags_ops(c_item_ops *ops, unsigned short set, unsigned short clear)
{
	FOR_ALL_ITEMS(item) {
		if (item->ci_ops == ops && (item->flags & CI_USED))
			item->flags = (item->flags & ~clear) | set;
	} END_ALL_ITEMS
}

void memory_manager::item_add_child(c_item_t *item, c_item_t *child)
{
	child->refs++;
	if (f_mfree == child) {
		if ((f_mfree = child->group.next) != 0)
			child->group.prev = 0;  // sic: every other removal clears the link of the new head
	} else {
		child->group.prev->group.next = child->group.next;
		if (child->group.prev->group.next)
			child->group.prev->group.next->group.prev = child->group.prev;
	}
	child->parent = item;
	LIST_INSERT(item->first_child, child, group);
}

void memory_manager::item_remove_child(c_item_t *child)
{
	c_item_t *parent = child->parent;

	LIST_REMOVE(parent->first_child, child, group);
	child->parent = 0;
	if ((child->group.next = f_mfree) != 0)
		f_mfree->group.prev = child;
	f_mfree = child;
	child->group.prev = 0;
	child->dec_refs(1);
}

int memory_manager::hwlru_free_last(int hw_type)
{
	lru_data *lru = &hw_types[hw_type]->lru;
	c_item_t *item;

	while ((item = lru->last) != 0) {
		if (item->hw_refs > 0) {
			item->hwlru_remove();
			continue;
		}
		if (item->refs == 0 && !(item->flags & CI_MEM))
			item->free_and_destroy();
		else
			item->ci_ops->hw_free(item);
		return 0;
	}
	return -1;
}

int memory_manager::mlru_free_last()
{
	c_item_t *item;

	while ((item = mem_lru.last) != 0) {
		if (item->locked > 0 || item->fixed > 0) {
			item->mlru_remove();
			continue;
		}
		if (item->refs == 0 && !(item->flags & CI_HW))
			item->free_and_destroy();
		else
			item->ci_ops->free(item);
		return 0;
	}
	return -1;
}

#define MAX_FRAMES 4

// Closes the gaps: an item whose block follows a free one moves down, another one moves into the smallest known gap that is large enough.
// size: stop as soon as a free block of this size exists.
void memory_manager::defragment(unsigned int size)
{
	static mem_block *frames[MAX_FRAMES];
	unsigned int i;

	for (i = 0; i < num_mems; i++) {
		int count = 0;
		if (!memories[i])
			continue;
		mem_block *b = (mem_block *)memories[i]->amem;
		while (b) {
			if (b->size & BLOCK_USED) {
				unsigned int need = b->size - BLOCK_USED;
				if (b->u.item && b->u.item->fixed <= 0) {
					int best = -1;
					for (int j = 0; j < count; j++)
						if (frames[j]->size >= need && (best < 0 ? true : frames[j]->size < frames[best]->size))
							best = j;
					if (b->next && b->prev && !(b->prev->size & BLOCK_USED)) {
						mem_block *prev = b->prev;
						sremove_free_mb(prev);
						if (count > 0 && frames[count - 1] == prev)
							count--;
						prev->u.item = b->u.item;
						prev->size = b->size;
						mem_block *next = b->next;
						c_item_t *item = b->u.item;
						item->ci_ops->move(item, (char *)prev + BLOCK_HEADER);
						mem_block *n = (mem_block *)((char *)prev + need + BLOCK_HEADER);
						n->prev = prev;
						n->next = next;
						n->size = (char *)next - (char *)n - BLOCK_HEADER;
						prev->next = n;
						next->prev = n;
						free_mem((char *)n + BLOCK_HEADER);
						b = prev->next;
						continue;
					} else if (best >= 0 && b->next) {
						sremove_free_mb(frames[best]);
						frames[best]->size = b->size;
						frames[best]->u.item = b->u.item;
						b->u.item->ci_ops->move(b->u.item, (char *)frames[best] + BLOCK_HEADER);
						if ((char *)frames[best]->next - (char *)frames[best] - need - BLOCK_HEADER >= sizeof(mem_block)) {
							mem_block *n = (mem_block *)((char *)frames[best] + need + BLOCK_HEADER);
							n->next = frames[best]->next;
							n->next->prev = n;
							n->prev = frames[best];
							frames[best]->next = n;
							n->size = (char *)n->next - (char *)n - BLOCK_HEADER;
							insert_free_mb(n);
							frames[best] = n;
						} else {
							count--;
							for (; best < count; best++)
								frames[best] = frames[best + 1];
						}
						mem_block *prev = b->prev;
						free_mem((char *)b + BLOCK_HEADER);
						b = prev->next;
					} else
						b = b->next;
				} else
					b = b->next;
			} else {
				if (b->size >= size)
					return;
				int j;
				for (j = 0; j < count; j++)
					if (frames[j] == b)
						break;
				if (j == count) {
					if (count == MAX_FRAMES) {
						for (j = MAX_FRAMES - 1; j > 0; j--)
							frames[j - 1] = frames[j];
						count = MAX_FRAMES - 1;
					}
					frames[count++] = b;
				}
				b = b->next;
			}
		}
	}
}

static void flags_string(char *s, c_item_t *item);
static char *size_string(char *s, int size, int width);
static const char *name_tail(const char *name, int max);

#define ITEM_NAME(item) ((item)->flags & CI_ANON ? "<anonymous>" : (item)->name)

// What to list: 0 blocks, 1 items, 2 memory LRU, 3 hardware LRUs; + 4: with the children.
void memory_manager::log_dump(int type)
{
	int total = 0;
	int count = 0;

	if ((type & 3) == 1) {
		message("Items in memory manager %8.8lx:", this);
		message("%-32.32s %-8.8s %8.8s %8.8s flags", "Name", "Itemsize", "pos/offs", "hw_cont");
		for (unsigned int i = 0; i < num_citas; i++) {
			int step = citems[i]->flags & CI_ANON ? offsetof(c_item_t, name) : sizeof(c_item_t);
			for (int j = 0; j < SECLEVEL_AR_SIZE; j++) {
				c_item_t *item = (c_item_t *)((char *)citems[i] + j * step);
				if ((item->flags & CI_USED) && !item->parent) {
					char sz[16], fl[16];
					flags_string(fl, item);
					message("%-32.32s %s %8.8lx %8.8lx %s", name_tail(ITEM_NAME(item), 32), size_string(sz, item->size, 8), item->mem_data, item->hw_data, fl);
					total += item->size;
					count++;
					if (type & 4) {
						for (c_item_t *child = item->first_child; child; child = child->group.next) {
							flags_string(fl, child);
							unsigned long offset = child->mem_offset;
							if (child->flags & CI_MEM)
								offset -= item->mem_offset;
							message(" %-31.31s %s %8.8lx %8.8lx %s", name_tail(ITEM_NAME(child), 31), size_string(sz, child->size, 8), offset, child->hw_data, fl);
							total += child->size;
							count++;
						}
					}
				}
			}
		}
	} else if ((type & 3) == 2) {
		message("Items in memory-lru for memory manager %8.8lx:", this);
		message("%-32.32s %-8.8s %8.8s %8.8s flags", "Name", "Itemsize", "pos/offs", "hw_cont");
		for (c_item_t *item = mem_lru.first; item; item = item->m_lru.next) {
			char sz[16], fl[16];
			flags_string(fl, item);
			message("%-32.32s %s %8.8lx %8.8lx %s", name_tail(ITEM_NAME(item), 32), size_string(sz, item->size, 8), item->mem_data, item->hw_data, fl);
			total += item->size;
			count++;
			if (type & 4) {
				for (c_item_t *child = item->first_child; child; child = child->group.next) {
					flags_string(fl, child);
					unsigned long offset = child->mem_offset;
					if (child->flags & CI_MEM)
						offset -= item->mem_offset;
					message(" %-31.31s %s %8.8lx %8.8lx %s", name_tail(ITEM_NAME(child), 31), size_string(sz, child->size, 8), offset, child->hw_data, fl);
					total += child->size;
					count++;
				}
			}
		}
	} else if ((type & 3) == 3) {
		message("Items in hw-lru for memory manager %8.8lx:", this);
		message("%-32.32s %-8.8s %8.8s %8.8s flags", "Name", "Itemsize", "pos/offs", "hw_cont");
		for (unsigned int i = 0; i < num_hwtypes; i++) {
			if (hw_types[i]) {
				message("---- hw %d (%s):", i, hw_types[i]->name);
				for (c_item_t *item = hw_types[i]->lru.first; item; item = item->hw_lru.next) {
					char sz[16], fl[16];  // the original prints the flags without setting them
					unsigned long offset;
					if (item->parent && (item->flags & CI_MEM))
						offset = item->mem_offset - item->parent->mem_offset;
					else
						offset = item->mem_offset;
					message("%-32.32s %s %8.8lx %8.8lx %s", name_tail(ITEM_NAME(item), 32), size_string(sz, item->size, 8), offset, item->hw_data, fl);
					total += item->size;
					count++;
				}
			}
		}
	} else if ((type & 3) == 0) {
		message("Blocks for memory manager %8.8lx:", this);
		message("%-32.32s %8.8s %8.8s %s", "Name", "MB-addr", "MB-Size", "Flags");
		for (unsigned int i = 0; i < num_mems; i++) {
			mem_pool *pool = memories[i];
			if (pool) {
				char sz[16], fl[16];
				message("memory pool %d (unaligned %8.8lx, size %s):", i, memories[i]->mem, size_string(sz, pool->size, -8));
				for (mem_block *b = (mem_block *)(((unsigned int)memories[i]->mem + 7) & ~7); b; b = b->next) {
					if ((b->size & BLOCK_USED) && b->u.item) {
						c_item_t *item = b->u.item;
						flags_string(fl, item);
						const char *name = name_tail(ITEM_NAME(item), 32);
						message("%-32.32s %8.8lx %s %s", name, b, size_string(sz, b->size & ~BLOCK_USED, 8), fl);
						total += item->size;
					}
					count++;
				}
			}
		}
	} else {
		error("unknown type in log_dump: %d", type & 3);
		return;
	}
	if (count)
		message("--\n%d entries, %d bytes occupied", count, total);
}

static void flags_string(char *s, c_item_t *item)
{
	if (item) {
		s[0] = item->flags & CI_USED ? 'u' : ' ';
		s[1] = item->flags & CI_ANON ? 'a' : ' ';
		s[2] = item->parent ? 'c' : ' ';
		s[3] = item->flags & CI_MEM ? 'm' : ' ';
		s[4] = item->flags & CI_HW ? 'h' : ' ';
		s[5] = item->flags & CI_DESTROY ? 'd' : ' ';
		s[6] = item->flags & CI_PRECACHE ? 'p' : ' ';
		s[7] = item->flags & CI_MLRU ? 'M' : ' ';
		s[8] = item->flags & CI_NOMLRU ? 'D' : ' ';
		s[9] = item->refs > 0 ? 'r' : ' ';
		s[10] = item->fixed > 0 ? 'f' : ' ';
		s[11] = item->locked > 0 ? 'l' : ' ';
		s[12] = 0;
	} else
		strcpy(s, "            ");
}

// An array: it stands directly behind the other data of the file (0x6cef4). Name ours.
static char size_units[] = "BKM";

// The size in the largest unit that needs fewer digits than the width. A negative width: no padding.
static char *size_string(char *s, int size, int width)
{
	unsigned int max = width > 0 ? width : -width;
	const char *unit = size_units;

	for (;;) {
		unsigned int digits = 0;
		for (int n = size; n > 0; n /= 10)
			digits++;
		if (digits < max)
			break;
		size = (unsigned int)size >> 10;
		unit++;
	}
	if (width >= 0)
		sprintf(s, "%*d%c", width, size, *unit);
	else
		sprintf(s, "%d%c", size, *unit);
	return s;
}

static const char *name_tail(const char *name, int max)
{
	int len = strlen(name);

	if (len > max)
		name += len - max;
	return name;
}
