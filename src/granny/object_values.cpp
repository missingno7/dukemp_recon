// granny.dll 0x20c40-0x20fe0. File and function names are ours.
#include "granny/granny_file.h"
#include "granny/text.h"
#include "granny/vector_types.h"

static char const *const StandardObject = "__Standard";

section_0f00 *FindObject(granny_file &File, section_0f04 const &Numbers, char const *Name)
{
	section_0f00 *Result = 0;
	for (uint32 Index = 0; Index < Numbers.GetCount() && !Result; ++Index) {
		section_0f00 *Object = File.GetObject(Numbers.GetNumber(Index));
		if (Object && TextIsEqual(File.GetText(Object->GetName()), Name, true)) {
			Result = Object;
		}
	}
	return Result;
}

char const *FindValue(granny_file &File, section_0f00 &Object, char const *Name)
{
	char const *Result = 0;
	for (uint32 Index = 0; Index < Object.GetCount() && !Result; ++Index) {
		section_0f01 *Entry = Object.GetPart(Index);
		if (Entry && TextIsEqual(File.GetText(Entry->GetName()), Name, true)) {
			section_0f02 *Value = Entry->GetPart(0);
			if (Value) {
				Result = File.GetText(Value->GetValue());
			}
		}
	}
	return Result;
}

char const *FindStandardValue(granny_file &File, section_0f04 const &Numbers, char const *Name)
{
	char const *Result = 0;
	section_0f00 *Object = FindObject(File, Numbers, StandardObject);
	if (Object) {
		Result = FindValue(File, *Object, Name);
	}
	return Result;
}

char const *FindStandardValue(granny_file &File, uint32 Index, char const *Name)
{
	char const *Result = 0;
	section_0b01_part *Part = File.GetPart0b01(Index);
	if (Part) {
		Result = FindStandardValue(File, Part->GetNumbers(), Name);
	}
	return Result;
}
