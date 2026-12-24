// granny.dll 0x30060-0x30f90: S3TC images (one, three or five in the name) to 32 bit pixels. The file name and all names are ours.
#include "granny/s3_decoder.h"

// The unit has a seventh initialiser, 0x30150, with an empty body: a file-static object with an empty constructor.
struct decoder_constant { decoder_constant() {} };
static decoder_constant const DecoderConstant;

static int32 Alpha4[16];
static int32 Alpha4High[16];
static int32 Red5[32];
static int32 Green6[64];
static int32 Blue5[32];
static int32 Absolute[512];
static int32 Third[256];
static int32 TablesMade;

// 0x30e70. The last two loops: the original's counter is part of a larger local object, not its first member. Only then does VC6 compute -Difference anew each time instead of
// counting it down in a register. What the object was is unknown; the pair of value and index is ours.
static void MakeTables()
{
	if (!TablesMade) {
		TablesMade = 1;
		int32 Index;
		for (Index = 0; Index < 16; ++Index) {
			int32 Value = Index * 255 / 15;
			Alpha4[Index] = Value;
			Alpha4High[Index] = Value << 24;
		}
		for (Index = 0; Index < 32; ++Index) {
			int32 Value = Index * 255 / 31;
			Red5[Index] = Value << 16;
			Blue5[Index] = Value;
		}
		for (Index = 0; Index < 64; ++Index) {
			Green6[Index] = (Index * 255 / 63) << 8;
		}
		for (Index = 0; Index < 256; ++Index) {
			Third[Index] = Index / 3;
		}
		struct {
			int32 Value, Difference;
		} Entry;
		for (Entry.Difference = -255; Entry.Difference < 0; ++Entry.Difference) {
			Entry.Value = -Entry.Difference;
			Absolute[Entry.Difference & 511] = Entry.Value;
		}
		for (; Entry.Difference < 256; ++Entry.Difference) {
			Entry.Value = Entry.Difference;
			Absolute[Entry.Difference & 511] = Entry.Value;
		}
	}
}

inline uint32 Expand(uint32 Color)
{
	return Green6[(Color >> 5) & 63] | Red5[Color >> 11] | Blue5[Color & 31];
}

inline uint32 MakeColor(uint32 Alpha, uint32 Red, uint32 Green, uint32 Blue)
{
	return (Alpha << 24) | (Red << 16) | (Green << 8) | Blue;
}

inline uint32 Red(uint32 Color) { return (Color >> 16) & 255; }
inline uint32 Green(uint32 Color) { return (Color >> 8) & 255; }
inline uint32 Blue(uint32 Color) { return Color & 255; }

void DecodeS3tc1(void *To, s3_color_block const *Source, uint32 Width, uint32 Height)
{
	uint32 *Dest = (uint32 *)To;
	MakeTables();
	uint32 BlocksX = Width / 4;
	uint32 BlocksY = Height / 4;
	uint32 BlockStep = Width * 3 - 4;
	uint32 RowStep = Width * 3;
	for (uint32 BlockY = BlocksY; BlockY; --BlockY) {
		for (uint32 BlockX = BlocksX; BlockX; --BlockX) {
			uint32 Colors[4];
			uint32 Color0 = Source->Color0;
			uint32 Color1 = Source->Color1;
			Colors[0] = Expand(Color0) | 0xff000000;
			Colors[1] = Expand(Color1) | 0xff000000;
			uint32 Bits = Source->Bits;
			if (Colors[0] > Colors[1]) {
				Colors[2] = MakeColor(255, (Red(Colors[0]) * 2 + Red(Colors[1])) / 3, (Green(Colors[0]) * 2 + Green(Colors[1])) / 3, (Blue(Colors[0]) * 2 + Blue(Colors[1])) / 3);
				Colors[3] = MakeColor(255, (Red(Colors[1]) * 2 + Red(Colors[0])) / 3, (Green(Colors[1]) * 2 + Green(Colors[0])) / 3, (Blue(Colors[1]) * 2 + Blue(Colors[0])) / 3);
			} else {
				Colors[2] = MakeColor(255, (Red(Colors[0]) + Red(Colors[1])) / 2, (Green(Colors[0]) + Green(Colors[1])) / 2, (Blue(Colors[0]) + Blue(Colors[1])) / 2);
				Colors[3] = 0;
			}
			Dest[0] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[1] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[2] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[3] = Colors[Bits & 3];
			Bits >>= 2;
			Dest += Width;
			Dest[0] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[1] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[2] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[3] = Colors[Bits & 3];
			Bits >>= 2;
			Dest += Width;
			Dest[0] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[1] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[2] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[3] = Colors[Bits & 3];
			Bits >>= 2;
			Dest += Width;
			Dest[0] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[1] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[2] = Colors[Bits & 3];
			Bits >>= 2;
			Dest[3] = Colors[Bits & 3];
			Dest -= BlockStep;
			++Source;
		}
		Dest += RowStep;
	}
}

void DecodeS3tc3(void *To, s3_explicit_block const *Source, uint32 Width, uint32 Height)
{
	uint32 *Dest = (uint32 *)To;
	MakeTables();
	uint32 BlocksX = Width / 4;
	uint32 BlocksY = Height / 4;
	uint32 BlockStep = Width * 3 - 4;
	uint32 RowStep = Width * 3;
	for (uint32 BlockY = BlocksY; BlockY; --BlockY) {
		for (uint32 BlockX = BlocksX; BlockX; --BlockX) {
			uint32 AlphaBits = Source->Alpha[0];
			uint32 Colors[4];
			uint32 Color0 = Source->Color.Color0;
			uint32 Color1 = Source->Color.Color1;
			Colors[0] = Expand(Color0);
			Colors[1] = Expand(Color1);
			uint32 Bits = Source->Color.Bits;
			if (Colors[0] > Colors[1]) {
				Colors[2] = MakeColor(0, (Red(Colors[0]) * 2 + Red(Colors[1])) / 3, (Green(Colors[0]) * 2 + Green(Colors[1])) / 3, (Blue(Colors[0]) * 2 + Blue(Colors[1])) / 3);
				Colors[3] = MakeColor(0, (Red(Colors[1]) * 2 + Red(Colors[0])) / 3, (Green(Colors[1]) * 2 + Green(Colors[0])) / 3, (Blue(Colors[1]) * 2 + Blue(Colors[0])) / 3);
			} else {
				Colors[2] = MakeColor(0, (Red(Colors[0]) + Red(Colors[1])) / 2, (Green(Colors[0]) + Green(Colors[1])) / 2, (Blue(Colors[0]) + Blue(Colors[1])) / 2);
				Colors[3] = 0xffff;
			}
			Dest[0] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[1] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[2] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[3] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest += Width;
			Dest[0] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[1] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[2] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[3] = Colors[Bits & 3] | Alpha4High[AlphaBits];
			Bits >>= 2;
			AlphaBits = Source->Alpha[1];
			Dest += Width;
			Dest[0] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[1] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[2] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[3] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest += Width;
			Dest[0] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[1] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[2] = Colors[Bits & 3] | Alpha4High[AlphaBits & 15];
			Bits >>= 2;
			AlphaBits >>= 4;
			Dest[3] = Colors[Bits & 3] | Alpha4High[AlphaBits];
			Dest -= BlockStep;
			++Source;
		}
		Dest += RowStep;
	}
}

void DecodeS3tc5(void *To, s3_interpolated_block const *Source, uint32 Width, uint32 Height)
{
	uint32 *Dest = (uint32 *)To;
	MakeTables();
	uint32 BlocksX = Width / 4;
	uint32 BlocksY = Height / 4;
	uint32 BlockStep = Width * 3 - 4;
	uint32 RowStep = Width * 3;
	for (uint32 BlockY = BlocksY; BlockY; --BlockY) {
		for (uint32 BlockX = BlocksX; BlockX; --BlockX) {
			uint32 Alphas[8];
			Alphas[0] = Source->Alpha0;
			Alphas[1] = Source->Alpha1;
			uint32 AlphaBits = *(uint32 const *)Source->AlphaBits;
			uint32 Colors[4];
			uint32 Color0 = Source->Color.Color0;
			uint32 Color1 = Source->Color.Color1;
			Colors[0] = Expand(Color0);
			Colors[1] = Expand(Color1);
			uint32 Bits = Source->Color.Bits;
			if (Colors[0] > Colors[1]) {
				Colors[2] = MakeColor(0, (Red(Colors[0]) * 2 + Red(Colors[1])) / 3, (Green(Colors[0]) * 2 + Green(Colors[1])) / 3, (Blue(Colors[0]) * 2 + Blue(Colors[1])) / 3);
				Colors[3] = MakeColor(0, (Red(Colors[1]) * 2 + Red(Colors[0])) / 3, (Green(Colors[1]) * 2 + Green(Colors[0])) / 3, (Blue(Colors[1]) * 2 + Blue(Colors[0])) / 3);
			} else {
				Colors[2] = MakeColor(0, (Red(Colors[0]) + Red(Colors[1])) / 2, (Green(Colors[0]) + Green(Colors[1])) / 2, (Blue(Colors[0]) + Blue(Colors[1])) / 2);
				Colors[3] = 0xffff;
			}
			if (Alphas[0] > Alphas[1]) {
				Alphas[2] = ((Alphas[0] * 6 + Alphas[1]) / 7) << 24;
				Alphas[3] = ((Alphas[0] * 5 + Alphas[1] * 2) / 7) << 24;
				Alphas[4] = ((Alphas[0] * 4 + Alphas[1] * 3) / 7) << 24;
				Alphas[5] = ((Alphas[0] * 3 + Alphas[1] * 4) / 7) << 24;
				Alphas[6] = ((Alphas[0] * 2 + Alphas[1] * 5) / 7) << 24;
				Alphas[7] = ((Alphas[0] * 1 + Alphas[1] * 6) / 7) << 24;
			} else {
				Alphas[2] = ((Alphas[0] * 4 + Alphas[1]) / 5) << 24;
				Alphas[3] = ((Alphas[0] * 3 + Alphas[1] * 2) / 5) << 24;
				Alphas[4] = ((Alphas[0] * 2 + Alphas[1] * 3) / 5) << 24;
				Alphas[5] = ((Alphas[0] + Alphas[1] * 4) / 5) << 24;
				Alphas[6] = 0;
				Alphas[7] = 0xff000000;
			}
			Alphas[0] <<= 24;
			Alphas[1] <<= 24;
			Dest[0] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[1] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[2] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[3] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest += Width;
			Dest[0] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[1] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[2] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[3] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			AlphaBits |= *(uint16 const *)(Source->AlphaBits + 4) << 8;
			Dest += Width;
			Dest[0] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[1] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[2] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[3] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest += Width;
			Dest[0] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[1] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[2] = Colors[Bits & 3] | Alphas[AlphaBits & 7];
			Bits >>= 2;
			AlphaBits >>= 3;
			Dest[3] = Colors[Bits & 3] | Alphas[AlphaBits];
			Dest -= BlockStep;
			++Source;
		}
		Dest += RowStep;
	}
}
