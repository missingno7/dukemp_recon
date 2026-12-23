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

section_1202::section_1202() { Clear(); }

section_1202::~section_1202() {}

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

section_1204::section_1204() { Clear(); }

section_1204::~section_1204() {}

void section_1204::Clear()
{
	Data = 0;
	Size = 0;
	Rest = 0;
}

section_1200::section_1200() { Clear(); }

section_1200::~section_1200() {}

void section_1200::Clear()
{
	First.Allocate(0);
	Second.Allocate(0);
}
