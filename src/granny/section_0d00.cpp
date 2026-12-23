// granny.dll 0x10f0-0x14c0. The file name is ours.
#include "granny/section_0d00.h"

bool section_0d00::GetColor(vector4 &Value) const
{
	bool Result = false;
	if (Color) {
		Value = vector4(Color);
		Result = true;
	} else
		Value = vector4(1.0f, 1.0f, 1.0f, 1.0f);
	return Result;
}

bool section_0d00::GetNumbers(uint32 &A, uint32 &B, uint32 &C) const
{
	bool Result = false;
	if (Numbers) {
		A = Numbers->E[0];
		B = Numbers->E[1];
		C = Numbers->E[2];
		Result = true;
	} else {
		A = 0;
		B = 0;
		C = 0;
	}
	return Result;
}

void section_0d00::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E0D00) {
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0D02:
					Color = (real32 const *)Child.GetData();
					break;
				case 0xCA5E0D03:
					Numbers = (three_numbers const *)Child.GetData();
					break;
			}
		}
	}
}

section_0d00::section_0d00() { Clear(); }

section_0d00::~section_0d00() {}

void section_0d00::Clear()
{
	Color = 0;
	Numbers = 0;
}
