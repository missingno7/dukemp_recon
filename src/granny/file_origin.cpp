// granny.dll 0x20fe0-0x21640. File and function names are ours.
#include "granny/file_origin.h"

vector3 const &file_origin::GetOrigin() const { return Origin; }

matrix3 const &file_origin::GetAxes() const { return Axes; }

void file_origin::Read(section const &Source)
{
	for (section Child = Source; Child.IsValid(); ++Child) {
		switch (Child.GetType()) {
			case 0xCA5E1003: {
				for (section Part = Child.GetChildren(); Part.IsValid(); ++Part) {
					switch (Part.GetType()) {
						case 0xCA5E1000:
							Read1000(Part);
							break;
						case 0xCA5E1001:
							Read1001(Part);
							break;
					}
				}
				break;
			}
			case 0xCA5E0200:
				Child.GetStrings()->Read(*(string_table_data const *)Child.GetData());
				break;
		}
	}
}

file_origin::file_origin() : Origin(Zero), Axes(Identity) {}

file_origin::~file_origin() {}

void file_origin::Read1000(section const &Source)
{
	section_1000_data const *Data = (section_1000_data const *)Source.GetData();
	field_0 = Source.GetString(Data->Texts[0]);
	field_4 = Source.GetString(Data->Texts[1]);
	field_8 = Source.GetString(Data->Texts[2]);
	field_c = Source.GetString(Data->Texts[3]);
}

void file_origin::Read1001(section const &Source)
{
	section_1001_data const *Data = (section_1001_data const *)Source.GetData();
	field_10 = Source.GetString(Data->Texts[0]);
	field_14 = Source.GetString(Data->Texts[1]);
	field_18 = Source.GetString(Data->Texts[2]);
	for (section Child = Source.GetChildren(); Child.IsValid(); ++Child) {
		switch (Child.GetType()) {
			case 0xCA5E1002: {
				section_1002_data const *Place = (section_1002_data const *)Child.GetData();
				Origin = vector3(Place->Origin);
				Axes = matrix3(Place->Axes);
				break;
			}
		}
	}
}
