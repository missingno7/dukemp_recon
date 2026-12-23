// granny.dll 0xf010-0xfc80. The file name is ours.
#include "granny/section_0c00.h"

static real32 NoVector[3];

uint32 section_0c08::Get0() const
{
	uint32 Result = 0;
	if (Data) {
		Result = *(uint32 const *)Data;
	}
	return Result;
}

uint32 section_0c08::GetCount() const { return SecondCount; }

uint32 section_0c08::GetNumber(uint32 Index) const
{
	uint32 Result = 0;
	if (Index < GetCount())
		Result = Second[Index];
	return Result;
}

void section_0c08::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0C08) {
		Data = Source.GetData();
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0C05:
					FirstCount = Child.GetSize(0) / sizeof(uint32);
					First = (uint32 *)Child.GetData(0);
					break;
				case 0xCA5E0C02:
					SecondCount = Child.GetSize(0) / sizeof(uint32);
					Second = (uint32 *)Child.GetData(0);
					break;
			}
		}
	}
}

section_0c08::section_0c08() { Clear(); }

section_0c08::~section_0c08() {}

void section_0c08::Clear()
{
	Data = 0;
	FirstCount = 0;
	First = 0;
	SecondCount = 0;
	Second = 0;
}

uint32 section_0c0a::Get0() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_0;
	}
	return Result;
}

real32 section_0c0a::Get4() const
{
	real32 Result = 0.0f;
	if (Data)
		Result = Data->field_4;
	return Result;
}

vector3 const &section_0c0a::Get8() const
{
	real32 const *Result = NoVector;
	if (Data)
		Result = Data->field_8;
	return *(vector3 const *)Result;
}

vector3 const &section_0c0a::Get14() const
{
	real32 const *Result = NoVector;
	if (Data)
		Result = Data->field_14;
	return *(vector3 const *)Result;
}

void section_0c0a::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0C0A)
		Data = (section_0c0a_data const *)Source.GetData();
}

section_0c0a::section_0c0a() {}

section_0c0a::~section_0c0a() {}

void section_0c0a::Clear() { Data = 0; }

uint32 section_0c03::Get0() const
{
	uint32 Result = 0;
	if (Data) {
		Result = *(uint32 const *)Data;
	}
	return Result;
}

section_0c0a *section_0c03::GetPart(uint32 Index)
{
	section_0c0a *Result = 0;
	if (Index < GetCount())
		Result = &Parts[Index];
	return Result;
}

void section_0c03::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0C03) {
		Data = Source.GetData();
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0C04:
					NumberCount = Child.GetSize(0) / sizeof(uint32);
					Numbers = (uint32 *)Child.GetData(0);
					break;
				case 0xCA5E0C09: {
					Parts.Resize(Child.GetChildCount(), true);
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part)
						Parts[Index++].Read(Part);
					break;
				}
			}
		}
	}
}

section_0c03::section_0c03() { Clear(); }

section_0c03::~section_0c03() {}

uint32 section_0c03::GetCount() const { return Parts.GetCount(); }

void section_0c03::Clear()
{
	Data = 0;
	NumberCount = 0;
	Numbers = 0;
}

uint32 section_0c00::GetFirstCount() const { return First.GetCount(); }

uint32 section_0c00::GetSecondCount() const { return Second.GetCount(); }

section_0c08 *section_0c00::GetFirst(uint32 Index)
{
	section_0c08 *Result = 0;
	if (Index < GetFirstCount())
		Result = &First[Index];
	return Result;
}

section_0c03 *section_0c00::GetSecond(uint32 Index)
{
	section_0c03 *Result = 0;
	if (Index < GetSecondCount())
		Result = &Second[Index];
	return Result;
}

void section_0c00::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0C00) {
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0C06: {
					Second.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part)
						Second[Index++].Read(Part);
					break;
				}
				case 0xCA5E0C07: {
					First.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part)
						First[Index++].Read(Part);
					break;
				}
			}
		}
	}
}

// Near: 0xf860, one byte differs in the unwind code (a stale slot number); the code is equal.
section_0c00::section_0c00() {}

section_0c00::~section_0c00() {}

void section_0c00::Clear()
{
	First.Allocate(0);
	Second.Allocate(0);
}
