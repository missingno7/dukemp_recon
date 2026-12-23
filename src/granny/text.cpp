// granny.dll 0x2fa60-0x2ff70: memory and text. The file name is ours.
#include "granny/array.h"
#include "granny/text.h"

enum {                                                           // bits of CharacterTypes
	ControlCharacter = 0x01,
	SpaceCharacter = 0x02,
	PunctuationCharacter = 0x04,
	UpperCharacter = 0x08,
	LowerCharacter = 0x10,
	HexadecimalDigit = 0x20,
	DecimalDigit = 0x40
};

static uint8 CharacterTypes[256] = {                             // 0x6f2c4
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x03, 0x03, 0x03, 0x03, 0x03, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x02, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04,
	0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04,
	0x04, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
	0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x04, 0x04, 0x04, 0x04, 0x04,
	0x04, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
	0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x04, 0x04, 0x04, 0x04, 0x01
};

int CompareText(char const *A, char const *B, bool &AHasMore, bool &BHasMore, bool CaseCounts)
{
	int Difference = 0;
	char const *AtA = A;
	char const *AtB = B;
	if (CaseCounts) {
		do {
			AHasMore = AtA && *AtA;
			BHasMore = AtB && *AtB;
			if (AHasMore && BHasMore)
				Difference = *AtA - *AtB;
			++AtA;
			++AtB;
		} while (Difference == 0 && AHasMore && BHasMore);
	} else {
		do {
			AHasMore = AtA && *AtA;
			BHasMore = AtB && *AtB;
			if (AHasMore && BHasMore)
				Difference = ToLower(*AtA) - ToLower(*AtB);
			++AtA;
			++AtB;
		} while (Difference == 0 && AHasMore && BHasMore);
	}
	if (Difference == 0)
		return 0;
	return Difference < 0 ? -1 : 1;
}

bool TextStartsEqual(char const *A, char const *B, bool &AHasMore, bool &BHasMore, bool CaseCounts)
{
	return CompareText(A, B, AHasMore, BHasMore, CaseCounts) == 0;
}

int CompareText(char const *A, char const *B, bool CaseCounts)
{
	bool AHasMore = false, BHasMore = false;
	int Result = CompareText(A, B, AHasMore, BHasMore, CaseCounts);
	if (!AHasMore && BHasMore)
		return -1;
	if (AHasMore && !BHasMore)
		return 1;
	return Result;
}

bool TextIsEqual(char const *A, char const *B, bool CaseCounts)
{
	bool AHasMore = false, BHasMore = false;
	return TextStartsEqual(A, B, AHasMore, BHasMore, CaseCounts) && !AHasMore && !BHasMore;
}

bool TextStartsWith(char const *Text, char const *Start, bool CaseCounts)
{
	bool TextHasMore = false, StartHasMore = false;
	return TextStartsEqual(Text, Start, TextHasMore, StartHasMore, CaseCounts) && !StartHasMore;
}

int32 TextToInteger(char const *Text)
{
	real64 Value = TextToReal(Text, false);
	int32 Result;
	__asm {
		fld Value
		fistp Result
	}
	return Result;
}

real64 TextToReal(char const *Text, bool FractionAllowed)
{
	real64 Sign = 1.0;
	if (*Text == '-') {
		Sign = -1.0;
		++Text;
	} else if (*Text == '+')
		++Text;
	bool Fraction = false;
	real64 Scale = 1.0;
	real64 Result = 0.0;
	for (char const *At = Text; *At; ++At) {
		if (IsDigit(*At)) {
			if (Fraction) {
				Result += DigitValue(*At) * Scale;
				Scale *= 0.1;
			} else
				Result = Result * 10.0 + DigitValue(*At);
		} else if (!Fraction && *At == '.' && FractionAllowed) {
			Fraction = true;
			Scale = 0.1;
		} else
			break;
	}
	return Result * Sign;
}

void MemoryCopy(void *To, void const *From, uint32 Size)
{
	uint8 *ToByte = (uint8 *)To;
	uint8 const *FromByte = (uint8 const *)From;
	while (Size--)
		*ToByte++ = *FromByte++;
}

uint32 TextLength(char const *Text)
{
	uint32 Length = 0;
	if (Text) {
		char const *End = Text;
		while (*End++) {
		}
		Length = End - Text - 1;
	}
	return Length;
}

bool IsDigit(char Character) { return (CharacterTypes[Character] & DecimalDigit) != 0; }

uint8 DigitValue(char Character)
{
	if (Character >= '0' && Character <= '9')
		return Character - '0';
	return 0;
}

char ToLower(char Character)
{
	if (Character >= 'A' && Character <= 'Z')
		Character += 'a' - 'A';
	return Character;
}
