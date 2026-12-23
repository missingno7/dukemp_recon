// granny.dll 0x2b150-0x2b430: cas::s3_texture_handler. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"
#include "granny/image_layout.h"
#include "granny/s3_decoder.h"
#include "granny/array.h"

namespace cas {

texture_handler *s3_texture_handler::Find(texture_data const &Source)
{
	bool Known = Source.Kind == 8 || Source.Kind == 9 || Source.Kind == 10;
	return Known ? this : 0;
}

texture_handler *s3_texture_handler::GetLayout(texture_data const &Source, void const *Data, image_layout &Layout)
{
	texture_handler *Result = 0;
	if (Find(Source)) {
		SetLayout2103(Layout, 8, 8, 8, 8);
		Layout.Width = Source.Width;
		Layout.Height = Source.Height;
		Layout.Stride = Layout.PixelSize * Source.Width;
		Layout.Size = Source.Size;
		if (Source.Kind == 8) {
			Layout.Kind = 2;
		} else if (Source.Kind == 9) {
			Layout.Kind = 3;
		} else {
			Layout.Kind = 4;
		}
		Result = this;
	}
	return Result;
}

texture_handler *s3_texture_handler::GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout)
{
	texture_handler *Result = 0;
	if (Find(Source)) {
		GetLayout(Source, Data, Layout);
		if (Wanted.Kind == 0) {
			Layout.Kind = 0;
			Layout.Size = Layout.Stride * Layout.Height;
		}
		Result = this;
	}
	return Result;
}

texture_handler *s3_texture_handler::Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To)
{
	if (Find(Source)) {
		if (Wanted.Kind == 0) {
			switch (Source.Kind) {
				case 8:
					DecodeS3tc1(To, (s3_color_block const *)Data, Wanted.Width, Wanted.Height);
					break;
				case 9:
					DecodeS3tc3(To, (s3_explicit_block const *)Data, Wanted.Width, Wanted.Height);
					break;
				case 10:
					DecodeS3tc5(To, (s3_interpolated_block const *)Data, Wanted.Width, Wanted.Height);
					break;
			}
		} else {
			MemoryCopy(To, Data, Source.Size);
		}
	}
	return this;
}

s3_texture_handler::s3_texture_handler() {}

s3_texture_handler::~s3_texture_handler() {}

}
