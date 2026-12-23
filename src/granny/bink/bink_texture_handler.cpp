// granny.dll 0x3c280-0x3c6d0: the memory functions of the RAD library and the handler that opens textures in the Bink format. One object: the initialisers of the file
// (0x3c280) stand in front of the memory functions (0x3c370). The class has no RTTI: its name is ours, as are all other names.
#include "granny/handlers.h"
#include "granny/image_layout.h"
#include "granny/bink/bink.h"

#include <stdlib.h>

typedef void *(__stdcall *rad_malloc_function)(unsigned int size);
typedef void (__stdcall *rad_free_function)(void *memory);

static rad_malloc_function user_malloc;
static rad_free_function user_free;

extern "C" void *__stdcall rad_allocate(unsigned int size)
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

extern "C" void __stdcall rad_release(void *memory)
{
	if (memory) {
		if (((unsigned char *)memory)[-2] == 3)
			((rad_free_function *)memory)[-2]((unsigned char *)memory - ((unsigned char *)memory)[-1]);
		else
			free((unsigned char *)memory - ((unsigned char *)memory)[-1]);
	}
}

namespace cas {

class bink_texture_handler : public texture_handler {            // 4 bytes, vtable 0x60354
public:
	texture_handler *Find(texture_data const &Source);
	texture_handler *GetLayout(texture_data const &Source, void const *Data, image_layout &Layout);
	texture_handler *GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout);
	texture_handler *Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To);
	bink_texture_handler();
	~bink_texture_handler();
};

texture_handler *bink_texture_handler::Find(texture_data const &Source)
{
	bool Known = Source.Kind == 2 || Source.Kind == 3 || Source.Kind == 4 || Source.Kind == 5;
	return Known ? this : 0;
}

// GetLayout 0x3c460 and GetLayoutAs 0x3c510 are near misses: near/bink_texture_handler_layouts.cpp.

texture_handler *bink_texture_handler::Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To)
{
	bool Alpha = Wanted.Bits[3] != 0;
	bool Reversed = (uint32)Wanted.Shift[0] < (uint32)Wanted.Shift[2];
	if (Source.Kind == 2 || Source.Kind == 3) {
		Reversed = !Reversed;
	}
	bink_set_sound_track(-1);
	struct bink *Movie = bink_open(Data, (Alpha ? 0x100000 : 0) | 0x7c084000);
	if (Movie) {
		bink_do_frame(Movie);
		unsigned int Format;
		if (Reversed) {
			Format = Alpha ? 6 : 2;
		} else {
			Format = Alpha ? 5 : 1;
		}
		bink_copy_to_buffer(Movie, To, Wanted.Stride, Wanted.Height, 0, 0, Format | 0x80000000);
		bink_close(Movie);
		return this;
	}
	return 0;
}

bink_texture_handler::bink_texture_handler() {}

bink_texture_handler::~bink_texture_handler() {}

}
