// granny.dll 0x20930-0x20c40. The file name is ours.
#include "granny/section.h"

section_node const *section::GetNode() const { return File->GetNode(Index); }

uint8 *section::GetData() const { return File->GetData(Index); }

uint32 section::GetType() const { return GetNode()->Type; }

uint32 section::GetChildCount() const
{
	uint32 Count = 0;
	section Child = GetChildren();
	while (Child.IsValid()) {
		++Child;
		++Count;
	}
	return Count;
}

uint32 section::GetDescendantCount() const { return GetNode()->DescendantCount; }

uint8 *section::GetData(uint32 Offset) const { return GetData() + Offset; }

uint32 section::GetSize(uint32 Offset) const { return File->GetSize(Index, Offset); }

char const *section::GetString(uint32 StringIndex) const { return Strings->Get(StringIndex); }

string_table const *section::GetStrings() const { return Strings; }

bool section::IsValid() const { return Index < End; }

section &section::operator++()
{
	if (OneLevel) {
		Index += GetDescendantCount();
	}
	++Index;
	return *this;
}

section section::GetDescendants() const { return section(*this, false, false); }

section section::GetChildren() const { return section(*this, true, true); }

section::section(section_file const *NewFile, string_table const *NewStrings, bool NewOneLevel)
	: File(NewFile), Strings(NewStrings), OneLevel(NewOneLevel), Index(0), End(NewFile->GetNodeCount())
{
}

section::section(section const &Parent, bool NewOneLevel, bool SkipParent)
	: File(Parent.File), Strings(Parent.Strings), OneLevel(NewOneLevel), Index(Parent.Index), End(Parent.End)
{
	if (IsValid()) {
		End = Index + GetDescendantCount() + 1;
		if (SkipParent) {
			++Index;
		}
	}
}

section::~section() {}
