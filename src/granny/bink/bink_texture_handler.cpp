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

// Near: 5 of 169 bytes, the register that holds Height and the order of the last two stores.
texture_handler *bink_texture_handler::GetLayout(texture_data const &Source, void const *Data, image_layout &Layout)
{
	texture_handler *Result = Find(Source);
	if (Result) {
		switch (Source.Kind) {
			case 2:
				SetLayout0123(Layout, 8, 8, 8, 0);
				break;
			case 3:
				SetLayout0123(Layout, 8, 8, 8, 8);
				break;
			case 4:
				SetLayout2103(Layout, 8, 8, 8, 0);
				break;
			case 5:
				SetLayout2103(Layout, 8, 8, 8, 8);
				break;
		}
		Layout.Width = Source.Width;
		Layout.Stride = (Layout.PixelSize * Source.Width + 15) & ~15;
		Layout.Size = Layout.Stride * Source.Height;
		Layout.Height = Source.Height;
		Layout.Kind = 0;
	}
	return Result;
}

// Near: 3 bytes, the register that holds Height.
texture_handler *bink_texture_handler::GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout)
{
	if (!Find(Source)) {
		return 0;
	}
	if (Wanted.Shift[0] == 0 && Wanted.Shift[1] == 8 && Wanted.Shift[2] == 16 && Wanted.Bits[3] == 0) {
		SetLayout0123(Layout, 8, 8, 8, 0);
	} else if (Wanted.Shift[0] == 0 && Wanted.Shift[1] == 8 && Wanted.Shift[2] == 16 && Wanted.Bits[3] != 0) {
		SetLayout0123(Layout, 8, 8, 8, 8);
	} else if (Wanted.Shift[0] == 16 && Wanted.Shift[1] == 8 && Wanted.Shift[2] == 0 && Wanted.Bits[3] == 0) {
		SetLayout2103(Layout, 8, 8, 8, 0);
	} else if (Wanted.Shift[0] == 16 && Wanted.Shift[1] == 8 && Wanted.Shift[2] == 0 && Wanted.Bits[3] != 0) {
		SetLayout2103(Layout, 8, 8, 8, 8);
	} else {
		SetLayout0123(Layout, 8, 8, 8, 8);
	}
	Layout.Width = Source.Width;
	Layout.Stride = (Layout.PixelSize * Layout.Width + 15) & ~15;
	Layout.Height = Source.Height;
	Layout.Size = Layout.Stride * Layout.Height;
	Layout.Kind = 0;
	return this;
}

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
		bink_decode_frame(Movie);
		unsigned int Format;
		if (Reversed) {
			Format = Alpha ? 6 : 2;
		} else {
			Format = Alpha ? 5 : 1;
		}
		bink_copy_frame(Movie, To, Wanted.Stride, Wanted.Height, 0, 0, Format | 0x80000000);
		bink_close(Movie);
		return this;
	}
	return 0;
}

bink_texture_handler::bink_texture_handler() {}

bink_texture_handler::~bink_texture_handler() {}

}
