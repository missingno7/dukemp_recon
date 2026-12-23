// granny.dll 0x264d0-0x26cb0. File and function names are ours. Each function returns the number of characters it wrote.
#include <math.h>
#include <stdarg.h>
#include "granny/text.h"
#include "granny/vector_types.h"

static char const UpperDigits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static char const LowerDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";

static uint32 WriteCharacter(uint32 Size, char *To, char Character)
{
	uint32 Result = 0;
	if (Size > 1) {
		*To = Character;
		Result = 1;
	}
	return Result;
}

static uint32 WriteUnsigned(uint32 Size, char *To, uint32 Value, uint32 Base, char const *Digits);

static uint32 WriteInteger(uint32 Size, char *To, int32 Value, uint32 Base, char const *Digits)
{
	uint32 Length = 0;
	if (Value < 0) {
		Length = WriteCharacter(Size, To, '-');
		Value = -Value;
	}
	return Length + WriteUnsigned(Size - Length, To + Length, Value, Base, Digits);
}

static uint32 WriteUnsigned(uint32 Size, char *To, uint32 Value, uint32 Base, char const *Digits)
{
	uint32 Length = 0;
	if (Value) {
		while (Value > 0) {
			Length += WriteCharacter(Size - Length, To + Length, Digits[(uint8)(Value % Base)]);
			Value /= Base;
		}
		if (Length > 0) {
			char *First = To;
			char *Last = To + Length - 1;
			while (First < Last) {
				char Character = *Last;
				*Last = *First;
				*First = Character;
				++First;
				--Last;
			}
		}
	} else {
		Length = WriteCharacter(Size, To, Digits[0]);
	}
	return Length;
}

static uint32 WriteReal(uint32 Size, char *To, real64 Value, real64 Base, uint32 Precision, char const *Digits)
{
	uint32 Length = 0;
	real64 Rest = Value;
	if (Value < 0.0) {
		Length = WriteCharacter(Size, To, '-');
		Rest = -Value;
	}
	if (Rest >= 1.0) {
		char *Start = To + Length;
		while (Rest >= 1.0) {
			Length += WriteCharacter(Size - Length, To + Length, Digits[(uint8)fmod(Rest, Base)]);
			Rest /= Base;
		}
		char *First = Start;
		char *Last = To + Length - 1;
		while (First < Last) {
			char Character = *Last;
			*Last = *First;
			*First = Character;
			++First;
			--Last;
		}
	} else {
		Length += WriteCharacter(Size - Length, To + Length, Digits[0]);
	}
	Rest = Value;
	if (Value > 0.0) {
		Length += WriteCharacter(Size - Length, To + Length, '.');
		while (Rest > 0.0 && Precision--) {
			Rest = fmod(Rest * Base, Base);
			Length += WriteCharacter(Size - Length, To + Length, Digits[(uint8)Rest]);
		}
	}
	return Length;
}

static uint32 WriteArguments(uint32 Size, char *To, char const *Format, va_list const &FirstArgument)
{
	uint32 Length = 0;
	va_list Arguments = FirstArgument;
	char const *At = Format;
	while (*At && Length < Size) {
		char const *Start = At;
		if (*Start == '%') {
			uint32 Precision = 6;
			while (true) {
				switch (*++At) {
					case ' ':
					case '#':
					case '+':
					case '-':
					case '0':
						continue;
					case '.':
						Precision = TextToInteger(++At);
						while (IsDigit(*At)) {
							++At;
						}
						--At;
						continue;
					case '*':
						Arguments += 4;
						continue;
					case '1':
					case '2':
					case '3':
					case '4':
					case '5':
					case '6':
					case '7':
					case '8':
					case '9':
						TextToInteger(At);
						while (IsDigit(*At)) {
							++At;
						}
						--At;
						continue;
					case 'c': {
						char Character = *(char *)Arguments;
						Arguments += 4;
						Length += WriteCharacter(Size - Length, To + Length, Character);
						break;
					}
					case 'd':
					case 'i': {
						int32 Value = *(int32 *)Arguments;
						Arguments += 4;
						Length += WriteInteger(Size - Length, To + Length, Value, 10, LowerDigits);
						break;
					}
					case 'o': {
						uint32 Value = *(uint32 *)Arguments;
						Arguments += 4;
						Length += WriteUnsigned(Size - Length, To + Length, Value, 8, LowerDigits);
						break;
					}
					case 'u': {
						uint32 Value = *(uint32 *)Arguments;
						Arguments += 4;
						Length += WriteUnsigned(Size - Length, To + Length, Value, 10, LowerDigits);
						break;
					}
					case 'x': {
						uint32 Value = *(uint32 *)Arguments;
						Arguments += 4;
						Length += WriteUnsigned(Size - Length, To + Length, Value, 16, LowerDigits);
						break;
					}
					case 'X': {
						uint32 Value = *(uint32 *)Arguments;
						Arguments += 4;
						Length += WriteUnsigned(Size - Length, To + Length, Value, 16, UpperDigits);
						break;
					}
					case 'f': {
						real64 Value = *(real64 *)Arguments;
						Arguments += 8;
						Length += WriteReal(Size - Length, To + Length, Value, 10.0, Precision, LowerDigits);
						break;
					}
					case 'C':
					case 'E':
					case 'G':
					case 'S':
					case 'e':
					case 'g':
						break;
					case 'n':
						*(uint32 *)Arguments = Length;                 // into the argument itself, not where it points to
						Arguments += 4;
						break;
					case 's': {
						char const * Text = *(char const * *)Arguments;
						Arguments += 4;
						if (Text) {
							while (*Text) {
								Length += WriteCharacter(Size - Length, To + Length, *Text++);
							}
						}
						break;
					}
					default:
						Length += WriteCharacter(Size - Length, To + Length, *At);
						break;
				}
				break;
			}
		} else {
			Length += WriteCharacter(Size - Length, To + Length, *At);
		}
		++At;
	}
	WriteCharacter(Size - Length, To + Length, 0);
	return Length;
}

uint32 FormatText(uint32 Size, char *To, char const *Format, ...)
{
	va_list Arguments;
	va_start(Arguments, Format);
	return WriteArguments(Size, To, Format, Arguments);
}
