// granny.dll 0x28060-0x282d0. File and function names are ours.
#include "granny/image_layout.h"

bool IsSameLayout(image_layout const &A, image_layout const &B)
{
	return A.PixelSize == B.PixelSize && A.Width == B.Width && A.Height == B.Height && A.Stride == B.Stride && A.Kind == B.Kind &&
	       A.Shift[0] == B.Shift[0] && A.Shift[1] == B.Shift[1] && A.Shift[2] == B.Shift[2] && A.Shift[3] == B.Shift[3] &&
	       A.Bits[0] == B.Bits[0] && A.Bits[1] == B.Bits[1] && A.Bits[2] == B.Bits[2] && A.Bits[3] == B.Bits[3];
}

void SetLayout(image_layout &Layout, int32 const *Bits, uint32 const *Order)
{
	uint32 Shift = 0;
	for (uint32 Index = 0; Index < 4; ++Index) {
		uint32 Channel = Order[Index];
		Layout.Bits[Channel] = Bits[Channel];
		Layout.Shift[Channel] = Shift;
		Shift += Bits[Channel];
	}
	Layout.PixelSize = (Shift + 7) / 8;
}

void SetLayout0123(image_layout &Layout, int32 Bits0, int32 Bits1, int32 Bits2, int32 Bits3)
{
	int32 Bits[4] = {Bits0, Bits1, Bits2, Bits3};
	uint32 Order[4] = {0, 1, 2, 3};
	Layout.Kind = 0;
	SetLayout(Layout, Bits, Order);
}

void SetLayout2103(image_layout &Layout, int32 Bits0, int32 Bits1, int32 Bits2, int32 Bits3)
{
	int32 Bits[4] = {Bits0, Bits1, Bits2, Bits3};
	uint32 Order[4] = {2, 1, 0, 3};
	Layout.Kind = 0;
	SetLayout(Layout, Bits, Order);
}
