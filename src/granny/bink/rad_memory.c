/* granny.dll 0x3c370-0x3c420: memory functions of the RAD library linked into granny.dll. All names are ours.
   Blocks are aligned to 32; the byte in front of the block holds the distance to the start, the byte before it says who gave the memory. */
#include <stdlib.h>

typedef void *(__stdcall *rad_malloc_function)(unsigned int size);
typedef void (__stdcall *rad_free_function)(void *memory);

static rad_malloc_function user_malloc;
static rad_free_function user_free;

void *__stdcall rad_allocate(unsigned int size)
{
	unsigned char *memory;
	unsigned char offset, owner;

	if (size == 0 || size == 0xffffffff)
		return 0;
	if (user_malloc) {
		memory = (unsigned char *)user_malloc(size + 64);
		if (memory) {
			if (memory == (unsigned char *)-1)
				return 0;
			owner = 3;
			goto align;
		}
	}
	memory = (unsigned char *)malloc(size + 64);
	if (memory == 0)
		return 0;
	owner = 0;
align:
	offset = (unsigned char)(64 - ((unsigned int)memory & 31));
	memory += offset;
	memory[-1] = offset;
	memory[-2] = owner;
	if (owner == 3)
		((rad_free_function *)memory)[-2] = user_free;
	return memory;
}

void __stdcall rad_release(void *memory)
{
	if (memory) {
		if (((unsigned char *)memory)[-2] == 3)
			((rad_free_function *)memory)[-2]((unsigned char *)memory - ((unsigned char *)memory)[-1]);
		else
			free((unsigned char *)memory - ((unsigned char *)memory)[-1]);
	}
}
