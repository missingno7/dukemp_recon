// granny.dll 0x21830-0x21da0. The file name is ours.
#include "granny/section_0304.h"

uint32 section_0303::Get0() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_0;
	}
	return Result;
}

uint32 section_0303::Get8() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_8;
	}
	return Result;
}

void const *section_0303::GetRest() const { return Rest; }

uint32 section_0303::GetRestSize() const { return Size; }

uint32 section_0303::Get4() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_4;
	}
	return Result;
}

void section_0303::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0303) {
		Data = (section_0303_data const *)Source.GetData();
		Size = Source.GetSize(sizeof(section_0303_data));
		Rest = Source.GetData(sizeof(section_0303_data));
	}
}

section_0303::section_0303() { Clear(); }

section_0303::~section_0303() {}

void section_0303::Clear()
{
	Data = 0;
	Size = 0;
	Rest = 0;
}

uint32 section_0304_part::GetCount() const { return Parts.GetCount(); }

section_0303 *section_0304_part::GetPart(uint32 Index)
{
	section_0303 *Result = 0;
	if (Index < GetCount()) {
		Result = &Parts[Index];
	}
	return Result;
}

void section_0304_part::Read(section const &Source)
{
	Clear();
	for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
		switch (Child.GetType()) {
			case 0xCA5E0F04:
				Numbers.Read(Child);
				break;
			case 0xCA5E0305: {
				Parts.Allocate(Child.GetChildCount());
				uint32 Index = 0;
				for (section Part = Child.GetChildren(); Part.IsValid(); ++Part) {
					Parts[Index].Read(Part);                      // Index stays 0 in the original too
				}
				break;
			}
		}
	}
}

section_0304_part::section_0304_part() { Clear(); }

section_0304_part::~section_0304_part() {}

void section_0304_part::Clear() { Parts.Allocate(0); }
