// A numbered node (0xca5e....) in the tree of a Granny file and an iterator over its neighbours. All names are ours.
#ifndef GRANNY_SECTION_H
#define GRANNY_SECTION_H
#include "granny/section_file.h"
#include "granny/string_table.h"

class section {                                                  // 0x14 bytes
public:
	section_node const *GetNode() const;                         // 0x20a20
	uint8 *GetData() const;                                      // 0x20a30
	uint32 GetType() const;                                      // 0x20a40
	uint32 GetChildCount() const;                                // 0x20a50
	uint32 GetDescendantCount() const;                           // 0x20ac0
	uint8 *GetData(uint32 Offset) const;                         // 0x20ad0
	uint32 GetSize(uint32 Offset) const;                         // 0x20ae0
	char const *GetString(uint32 Index) const;                   // 0x20b00
	string_table const *GetStrings() const;                      // 0x20b10
	bool IsValid() const;                                        // 0x20b20
	section &operator++();                                       // 0x20b30
	section GetDescendants() const;                              // 0x20b50, this node and all below it
	section GetChildren() const;                                 // 0x20b80
	section(section_file const *NewFile, string_table const *NewStrings, bool NewOneLevel);      // 0x20bb0
	section(section const &Parent, bool NewOneLevel, bool SkipParent);                           // 0x20be0
	~section();                                                  // 0x14a0

private:
	section_file const *File;                                    // 0x00
	string_table const *Strings;                                 // 0x04
	bool OneLevel;                                               // 0x08, ++ steps over descendants
	uint32 Index;                                                // 0x0c
	uint32 End;                                                  // 0x10
};

#endif
