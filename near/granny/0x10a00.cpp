// granny 0x10a00 (src/granny/section_1200.cpp, in front of the constructor): 685 bytes instead of 661; 25 compiles. The statements agree; in the case 0xca5e1203 the original calls the vector destructor 0x10e10, ours expands it. By the budget rule 3 more inline sites are missing behind the second Resize.
#include "granny/section_1200.h"

void section_1200::Read(section const &Source)
{
	Clear();
	if (Source.GetType() == 0xCA5E1200) {
		for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E1201: {
					First.Resize(Child.GetChildCount(), true);
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part) {
						First[Index++].Read(Part);
					}
					break;
				}
				case 0xCA5E1203: {
					Second.Resize(Child.GetChildCount(), true);
					uint32 Index = 0;
					for (section Part = Child.GetChildren(); Part.IsValid(); ++Part) {
						Second[Index++].Read(Part);
					}
					break;
				}
			}
		}
	}
}
