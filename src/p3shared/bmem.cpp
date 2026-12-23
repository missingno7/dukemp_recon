// Allocator of equal small items in large blocks. A block starts with the pointer to the previous block.
#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "heap.h"
#include "p3/p3_asm.h"

bmem_manager::bmem_manager()
{
	f_block = NULL;
	f_free_item = NULL;
}

bmem_manager::~bmem_manager()
{
	void *next;
	for (void *b = f_block; b; b = next) {
		next = *(void **)b;
		free_bm_block(b);
	}
}

void bmem_manager::set_pars(unsigned int size, int num)
{
	if (size < sizeof(void *))
		size = sizeof(void *);
	str_size = (size + 3) & ~3;
	str_anum = num;
}

// The blocks with their link and the overhead of the allocator fill a power of two.
void bmem_manager::set_pars_al(unsigned int size, int num)
{
	unsigned int total = size * num;
	total = 1 << highest_bit(total + total - 1);
	set_pars(size, (total - 4) / size);
}

void bmem_manager::set_pars_als(unsigned int size, int num, unsigned int extra)
{
	unsigned int total = size * num;
	total = 1 << highest_bit(total + total - 1);
	set_pars(size, (total - 4 - extra) / size);
}

void *bmem_manager::alloc()
{
	if (!f_free_item) {
		void *old = f_block;
		f_block = alloc_bm_block();
		*(void **)f_block = old;
		f_free_item = (char *)f_block + sizeof(void *);
		void *item = f_free_item;
		for (int i = str_anum - 1; i; i--) {
			*(void **)item = (char *)item + str_size;
			item = *(void **)item;
		}
		*(void **)item = NULL;
	}
	void *r = f_free_item;
	f_free_item = *(void **)f_free_item;
	return r;
}

void bmem_manager::free(void *item)
{
	*(void **)item = f_free_item;
	f_free_item = item;
}

void *bmem_manager::alloc_bm_block()
{
	return mem_sys_alloc(str_anum * str_size + sizeof(void *));
}

void bmem_manager::free_bm_block(void *b)
{
	mem_sys_free(b);
}
