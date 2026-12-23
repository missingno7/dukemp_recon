// granny.dll 0x1d020-0x1d360: cas::arbitrary_texture_converter. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"
#include "granny/image_layout.h"

uint32 MakeMask(int32 First, int32 End);
uint32 ShiftLeft(uint32 Value, int32 Shift);

namespace cas {

texture_converter *arbitrary_texture_converter::Find(image_layout const &From, image_layout const &To)
{
	return From.Kind == To.Kind ? this : 0;
}

texture_converter *arbitrary_texture_converter::Convert(image_layout const &From, uint8 const *FromPixels, image_layout const &To, uint8 *ToPixels)
{
	texture_converter *Result = 0;
	if (Find(From, To)) {
		int32 Shifts[4];
		uint32 Masks[4];
		for (int32 Channel = 0; Channel < 4; ++Channel) {
			int32 FromShift = From.Shift[Channel];
			int32 FromBits = From.Bits[Channel];
			int32 ToShift = To.Shift[Channel];
			int32 ToBits = To.Bits[Channel];
			int32 Shift = ToBits - FromBits - FromShift + ToShift;
			int32 First = FromShift + Shift;
			uint32 Mask = 0;
			if (ToBits > 0) {
				Mask = MakeMask(First > ToShift ? First : ToShift, First + FromBits);
			}
			Shifts[Channel] = Shift;
			Masks[Channel] = Mask;
		}
		uint32 FromSkip = From.Stride - From.PixelSize * From.Width;
		uint32 ToSkip = To.Stride - To.PixelSize * To.Width;
		for (uint32 Row = From.Height; Row; --Row) {
			for (uint32 Column = From.Width; Column; --Column) {
				uint32 Pixel = *(uint32 const *)FromPixels;
				FromPixels += From.PixelSize;
				*(uint32 *)ToPixels = (ShiftLeft(Pixel, Shifts[0]) & Masks[0]) + (ShiftLeft(Pixel, Shifts[1]) & Masks[1]) + (ShiftLeft(Pixel, Shifts[2]) & Masks[2]) + (ShiftLeft(Pixel, Shifts[3]) & Masks[3]);
				ToPixels += To.PixelSize;
			}
			FromPixels += FromSkip;
			ToPixels += ToSkip;
		}
		Result = this;
	}
	return Result;
}

}

uint32 MakeMask(int32 First, int32 End)
{
	uint32 Result = 0;
	for (int32 Bit = First; Bit < End; ++Bit) {
		Result |= 1 << Bit;
	}
	return Result;
}

uint32 ShiftLeft(uint32 Value, int32 Shift)
{
	if (Shift > 0) {
		return Value << Shift;
	} else {
		return Value >> -Shift;
	}
}

namespace cas {

arbitrary_texture_converter::arbitrary_texture_converter() {}

arbitrary_texture_converter::~arbitrary_texture_converter() {}

}
