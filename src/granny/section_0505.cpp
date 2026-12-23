// granny.dll 0x22180-0x22690. The file name is ours.
#include "granny/section_0505.h"

static real32 NoPosition[3];
static real32 NoRotation[4] = {0.0f, 0.0f, 0.0f, 1.0f};
static real32 NoScale[9] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};

uint32 section_0506::GetParent() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->field_0;
	}
	return Result;
}

real32 const *section_0506::GetPosition() const
{
	real32 const *Result = NoPosition;
	if (Data) {
		Result = Data->Position;
	}
	return Result;
}

real32 const *section_0506::GetRotation() const
{
	real32 const *Result = NoRotation;
	if (Data) {
		Result = Data->Rotation;
	}
	return Result;
}

real32 const *section_0506::GetScale() const
{
	real32 const *Result = NoScale;
	if (Data) {
		Result = Data->Scale;
	}
	return Result;
}

void section_0506::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0506) {
		Data = (section_0506_data const *)Source.GetData();
	}
}

section_0506::section_0506() { Clear(); }

section_0506::~section_0506() {}

void section_0506::Clear()
{
	Data = 0;
	field_4 = 0;
}

uint32 section_0505::GetCount() const { return Parts.GetCount(); }

section_0506 *section_0505::GetPart(uint32 Index)
{
	section_0506 *Result = 0;
	if (Index < GetCount()) {
		Result = &Parts[Index];
	}
	return Result;
}

void section_0505::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0505) {
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0508: {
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

section_0505::section_0505() { Clear(); }

section_0505::~section_0505() {}

void section_0505::Clear() { Parts.Allocate(0); }
