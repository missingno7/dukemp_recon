// granny.dll 0xebc0-0xf010: the string class. The file name is ours.
#include "granny/array.h"
#include "granny/granny_string.h"
#include "granny/text.h"

static string_block EmptyBlock(1, 0, "");

string_block *NewBlock(char const *Text, uint32 Length)
{
	string_block *Block = new string_block(0, Length, new char[Length + 1]);
	MemoryCopy(Block->Text, Text, Length);
	Block->Text[Length] = 0;
	return Block;
}

string_block *AddReference(string_block *Block)
{
	++Block->References;
	return Block;
}

void Release(string_block *Block)
{
	if (--Block->References == 0 && Block != &EmptyBlock) {
		delete[] Block->Text;
		delete Block;
	}
}

void Concatenate(string_block *&Block, uint32 LengthA, char const *TextA, uint32 LengthB, char const *TextB)
{
	uint32 Length = LengthA + LengthB;
	string_block *NewBlock = new string_block(0, Length, new char[Length + 1]);
	MemoryCopy(NewBlock->Text, TextA, LengthA);
	MemoryCopy(NewBlock->Text + LengthA, TextB, LengthB);
	NewBlock->Text[Length] = 0;
	Release(Block);
	Block = AddReference(NewBlock);
}

void Append(string &To, uint32 Length, char const *Text) { Concatenate(To.Block, To.Block->Length, To.Block->Text, Length, Text); }

char const *string::GetText() const { return Block->Text; }

string::string() : Block(AddReference(&EmptyBlock)) {}

string::string(char const *Text) : Block(AddReference(NewBlock(Text, TextLength(Text)))) {}

string::string(string const &Other) : Block(AddReference(Other.Block)) {}

string &string::operator=(char const *Text)
{
	Release(Block);
	Block = AddReference(NewBlock(Text, TextLength(Text)));
	return *this;
}

string &string::operator=(string const &Other)
{
	Release(Block);
	Block = AddReference(Other.Block);
	return *this;
}

string &string::operator+=(char const *Text)
{
	Append(*this, TextLength(Text), Text);
	return *this;
}

int string::Compare(char const *Other) const { return CompareText(GetText(), Other, true); }

int string::Compare(string const &Other) const { return CompareText(GetText(), Other.GetText(), true); }

string::~string() { Release(Block); }
