// granny.dll 0x10830-0x11070. The file name is ours.
#include "granny/section_1200.h"

void section_1202::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E1202) {
		Data = (section_1202_data const *)Source.GetData();
		Size = Source.GetSize(12);
		Rest = Source.GetData(12);
	}
}

void section_1202::Clear()
{
	Data = 0;
	Size = 0;
	Rest = 0;
}

uint32 section_1202::Get0() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_0;
	}
	return Result;
}

uint32 section_1202::Get8() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_8;
	}
	return Result;
}

void section_1204::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E1204) {
		Data = (section_1202_data const *)Source.GetData();
		Size = Source.GetSize(12);
		Rest = Source.GetData(12);
	}
}

void section_1204::Clear()
{
	Data = 0;
	Size = 0;
	Rest = 0;
}

// The same text as the list reader of granny_file (ReadList), expanded here: inline, or the second delete[] is not left as a call.
template <class T> inline void ReadParts(section const &Source, array<T> &List, uint32 First, bool Wanted)
{
	if (Wanted) {
		List.Resize(Source.GetChildCount() + First, true);
		for (section Part = Source.GetChildren(); Part.IsValid(); ++Part) {
			List[First++].Read(Part);
		}
	}
}

void section_1200::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E1200) {
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E1201:
					ReadParts(Child, First, 0, true);
					break;
				case 0xCA5E1203:
					ReadParts(Child, Second, 0, true);
					break;
			}
		}
	}
}

section_1200::section_1200() { Clear(); }

section_1200::~section_1200() {}

void section_1200::Clear()
{
	First.Allocate(0);
	Second.Allocate(0);
}

// Behind section_1200::Read: with the empty destructors visible before it, Read has no unwinding for new[].
section_1202::section_1202() { Clear(); }
section_1202::~section_1202() {}
section_1204::section_1204() { Clear(); }
section_1204::~section_1204() {}

uint32 section_1204::Get0() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_0;
	}
	return Result;
}

uint32 section_1204::Get8() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_8;
	}
	return Result;
}

uint32 section_1204::GetRestSize() const { return Size; }

void const *section_1204::GetRest() const { return Rest; }

uint32 section_1200::GetSecondCount() const { return Second.GetCount(); }

section_1204 *section_1200::GetSecond(uint32 Index)
{
	section_1204 *Result = 0;
	if (Index < GetSecondCount()) {
		Result = &Second[Index];
	}
	return Result;
}
