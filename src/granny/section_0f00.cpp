// granny.dll 0xff00-0x10830. The file name is ours.
#include "granny/section_0f00.h"

uint32 section_0f02::GetValue() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->Value;
	}
	return Result;
}

void section_0f02::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0F02) {
		Data = (section_0f02_data const *)Source.GetData();
		Size = Source.GetSize(8);
		Rest = Source.GetData(8);
	}
}

section_0f02::section_0f02() { Clear(); }

section_0f02::~section_0f02() {}

void section_0f02::Clear()
{
	Data = 0;
	Size = 0;
	Rest = 0;
}

uint32 section_0f01::GetName() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->Name;
	}
	return Result;
}

uint32 section_0f01::GetCount() const { return Parts.GetCount(); }

section_0f02 *section_0f01::GetPart(uint32 Index)
{
	section_0f02 *Result = 0;
	if (Index < GetCount()) {
		Result = &Parts[Index];
	}
	return Result;
}

void section_0f01::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0F01) {
		Data = (section_0f00_data const *)Source.GetData();
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0F06: {
					Parts.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part) {
						Parts[Index++].Read(Part);
					}
					break;
				}
			}
		}
	}
}

section_0f01::section_0f01() { Clear(); }

section_0f01::~section_0f01() {}

void section_0f01::Clear()
{
	Data = 0;
	Parts.Allocate(0);
}

uint32 section_0f00::GetName() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->Name;
	}
	return Result;
}

uint32 section_0f00::GetCount() const { return Parts.GetCount(); }

section_0f01 *section_0f00::GetPart(uint32 Index)
{
	section_0f01 *Result = 0;
	if (Index < GetCount()) {
		Result = &Parts[Index];
	}
	return Result;
}

void section_0f00::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0F00) {
		Data = (section_0f00_data const *)Source.GetData();
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0F05: {
					Parts.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part) {
						Parts[Index++].Read(Part);
					}
					break;
				}
			}
		}
	}
}

section_0f00::section_0f00() { Clear(); }

section_0f00::~section_0f00() {}

void section_0f00::Clear()
{
	Data = 0;
	Parts.Allocate(0);
}
