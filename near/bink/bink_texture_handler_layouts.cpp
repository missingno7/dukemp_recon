// Near misses of granny.dll 0x3c460 (GetLayout, 5 bytes) and 0x3c510 (GetLayoutAs, 3 bytes): only the registers that hold Height and the order of the two last stores
// differ. Both belong into src/granny/bink/bink_texture_handler.cpp.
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

