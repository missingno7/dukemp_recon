// granny.dll 0x282d0-0x28850. File and function names are ours.
#include "granny/texture_image.h"
#include "granny/vector_types.h"

static uint32 GetGain(uint32 From, uint32 To);
static uint32 GetLoss(uint32 From, uint32 To);
static uint32 GetDistance(uint32 A, uint32 B);
static uint32 RoundUp4(uint32 Size);

// The larger, the worse: lost bits count more than wasted ones, and those more than a different order of the channels.
uint32 image_loader::GetDifference(image_layout const &From, image_layout const &To)
{
	uint32 ChannelWeights[4] = {10, 25, 5, 2};
	uint32 Result = (From.Kind != To.Kind) * 1000000000;
	Result += (From.Bits[3] > 0 && To.Bits[3] == 0) * 100000000;
	for (uint32 Channel = 0; Channel < 4; ++Channel) {
		uint32 Weight = ChannelWeights[Channel];
		Result += GetLoss(From.Bits[Channel], To.Bits[Channel]) * Weight * 200000;
		Result += GetGain(From.Bits[Channel], To.Bits[Channel]) * Weight * 500;
		Result += GetDistance(From.Shift[Channel], To.Shift[Channel]) * Weight;
	}
	return Result;
}

static uint32 GetGain(uint32 From, uint32 To) { return To > From ? To - From : 0; }

static uint32 GetLoss(uint32 From, uint32 To) { return From > To ? From - To : 0; }

static uint32 GetDistance(uint32 A, uint32 B) { return A > B ? A - B : B - A; }

static uint32 RoundUp4(uint32 Size) { return (Size + 3) & ~3; }

bool image_loader::Load(texture_image const &Image, image_layout &Layout, owned_pointer<uint8> &Pixels)
{
	bool Result = false;
	texture_data const &Data = Image.Data;
	uint8 const *Source = Image.Pixels.GetPointer();
	image_layout Found;
	cas::texture_handler *Reader = Handler->GetLayoutAs(Data, Source, Layout, Found);
	if (Reader) {
		bool Same = IsSameLayout(Layout, Found);
		owned_pointer<uint8> Buffer;
		uint8 *To;
		if (Same) {
			Layout.Size = Found.Size;
			Pixels.Exchange(new uint8[RoundUp4(Found.Size)], true);
			To = Pixels.GetPointer();
		} else {
			Buffer.Exchange(new uint8[Found.Stride * Found.Height], true);
			To = Buffer.GetPointer();
			Layout.Size = Layout.Stride * Layout.Height;
			Pixels.Exchange(new uint8[RoundUp4(Layout.Size) + 4], true);
		}
		if (Reader->Convert(Data, Source, Found, To)) {
			if (Same) {
				Result = true;
			} else if (Converter->Convert(Found, To, Layout, Pixels.GetPointer())) {
				Result = true;
			}
		}
	}
	return Result;
}
