// granny.dll 0xfc80-0xff00. The file name is ours.
#include "granny/section_0f04.h"

uint32 section_0f04::GetCount() const { return Numbers.GetCount(); }

uint32 section_0f04::GetNumber(uint32 Index) const
{
	uint32 Result = 0;
	if (Index < GetCount()) {
		Result = Numbers[Index];
	}
	return Result;
}

void section_0f04::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0F04) {
		uint32 Count = Source.GetSize(0) / sizeof(uint32);
		uint32 const *Data = (uint32 const *)Source.GetData(0);
		Numbers.Allocate(Count);
		for (uint32 Index = 0; Index < Count; ++Index) {
			Numbers[Index] = Data[Index];
		}
	}
}

section_0f04::section_0f04() { Clear(); }

section_0f04::~section_0f04() {}

void section_0f04::Clear() { Numbers.Allocate(0); }
