// granny.dll 0x21ed0-0x22180: the table of texts. The file name is ours.
#include "granny/string_table.h"

char const *string_table::Get(uint32 Index) const
{
	char const *Result = 0;
	if (Index < Strings.GetCount())
		Result = Strings[Index];
	return Result;
}

void string_table::Read(string_table_data const &Source)
{
	Text.Allocate(Source.Size);
	MemoryCopy(&Text[0], Source.Text, Source.Size);
	Strings.Allocate(Source.Count);
	if (Source.Count > 0) {
		uint32 Index = 0;
		Strings[Index++] = Text.Begin();
		for (char const *At = Text.Begin(); At != Text.End() && Index < Strings.GetCount(); ++At)
			if (*At == 0)
				Strings[Index++] = At + 1;
	}
}

string_table::string_table() {}

string_table::~string_table() {}
