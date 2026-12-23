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
