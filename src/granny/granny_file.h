// The class with everything that was read from a Granny file (unit 0x226b0, package G7). Only what other units use. All names are ours.
#ifndef GRANNY_GRANNY_FILE_H
#define GRANNY_GRANNY_FILE_H
#include "granny/section_0b01.h"
#include "granny/section_0f00.h"

class granny_file {
public:
	char const *GetText(uint32 Index);                           // 0x228c0
	section_0f00 *GetObject(uint32 Index);                       // 0x228f0
	section_0b01_part *GetPart0b01(uint32 Index);                // 0x22930
};

// Texts an object of the file carries: name and value.
section_0f00 *FindObject(granny_file &File, section_0f04 const &Numbers, char const *Name);          // 0x20e50
char const *FindValue(granny_file &File, section_0f00 &Object, char const *Name);                    // 0x20ee0
char const *FindStandardValue(granny_file &File, section_0f04 const &Numbers, char const *Name);     // 0x20f70, of the object __Standard
char const *FindStandardValue(granny_file &File, uint32 Index, char const *Name);                    // 0x20fb0

#endif
