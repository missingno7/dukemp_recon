// The library's string: a pointer to a counted block that all copies share. All names are ours.
#ifndef GRANNY_STRING_H
#define GRANNY_STRING_H
#include "granny/granny_types.h"

struct string_block {                                            // 0x0c bytes
	string_block(uint32 NewReferences, uint32 NewLength, char *NewText) : References(NewReferences), Length(NewLength), Text(NewText) {}

	uint32 References;                                           // 0x00
	uint32 Length;                                               // 0x04, without the final zero
	char *Text;                                                  // 0x08
};

class string {                                                   // 4 bytes
public:
	char const *GetText() const;                                 // 0xeea0
	string();                                                    // 0xeeb0
	string(char const *Text);                                    // 0xeed0
	string(string const &Other);                                 // 0xef00
	string &operator=(char const *Text);                         // 0xef20
	string &operator=(string const &Other);                      // 0xef50
	string &operator+=(char const *Text);                        // 0xef80
	int Compare(char const *Other) const;                        // 0xefb0, case counts
	int Compare(string const &Other) const;                      // 0xefd0
	~string();                                                   // 0xf000

	friend void Append(string &To, uint32 Length, char const *Text);

private:
	string_block *Block;                                         // 0x00
};

#endif
