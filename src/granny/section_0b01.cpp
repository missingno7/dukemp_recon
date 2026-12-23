// granny.dll 0x21640-0x21830. The file name is ours.
#include "granny/section_0b01.h"

void section_0b01_part::Read(section const &Source)
{
	Clear();
	for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
		switch (Child.GetType()) {
			case 0xCA5E0F04:
				Numbers.Read(Child);
				break;
		}
	}
}

section_0b01_part::section_0b01_part() { Clear(); }

section_0b01_part::~section_0b01_part() {}

void section_0b01_part::Clear() {}
