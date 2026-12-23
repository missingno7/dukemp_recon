// granny.dll 0x2dd00-0x2dee0: cas::raw_texture_handler. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"
#include "granny/image_layout.h"
#include "granny/array.h"

namespace cas {

texture_handler *raw_texture_handler::Find(texture_data const &Source)
{
	bool Known = Source.Kind == 0 || Source.Kind == 1 || Source.Kind == 6;
	return Known ? this : 0;
}

texture_handler *raw_texture_handler::GetLayout(texture_data const &Source, void const *Data, image_layout &Layout)
{
	texture_handler *Result = 0;
	if (Find(Source)) {
		SetLayout0123(Layout, 8, 8, 8, Source.Kind == 1 ? 8 : 0);
		if (Source.Kind == 6) {
			Layout.PixelSize = 3;
		} else {
			Layout.PixelSize = 4;
		}
		Layout.Width = Source.Width;
		Layout.Height = Source.Height;
		Layout.Stride = Layout.PixelSize * Source.Width;
		Layout.Size = Layout.Stride * Source.Height;
		Result = this;
	}
	return Result;
}

texture_handler *raw_texture_handler::Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To)
{
	MemoryCopy(To, Data, Source.Size);
	return this;
}

raw_texture_handler::raw_texture_handler() {}

raw_texture_handler::~raw_texture_handler() {}

}
