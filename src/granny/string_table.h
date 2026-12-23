// The texts of a file: zero-terminated, one behind the other, reached by number. All names are ours.
#ifndef GRANNY_STRING_TABLE_H
#define GRANNY_STRING_TABLE_H
#include "granny/array.h"

struct string_table_data {                                       // as it stands in the file
	uint32 Count;
	uint32 Size;
	char Text[1];
};

class string_table {                                             // 0x10 bytes
public:
	char const *Get(uint32 Index) const;                         // 0x21fc0, 0 if there is no such text
	void Read(string_table_data const &Source);                  // 0x21fe0
	string_table();                                              // 0x220a0
	~string_table();                                             // 0x22120

private:
	array<char const *> Strings;                                 // 0x00
	array<char> Text;                                            // 0x08
};

#endif
