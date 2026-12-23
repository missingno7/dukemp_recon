// The class with everything that was read from a Granny file (unit 0x226b0, package G7). Only what other units use. All names are ours.
#ifndef GRANNY_GRANNY_FILE_H
#define GRANNY_GRANNY_FILE_H
#include "granny/section_0b01.h"
#include "granny/section_0f00.h"

class granny_file {                                              // 0xbc bytes
public:
	char const *GetText(uint32 Index);                           // 0x228c0
	section_0f00 *GetObject(uint32 Index);                       // 0x228f0
	class file_origin &GetOrigin();                              // 0x228d0
	section_0b01_part *GetPart0b01(uint32 Index);                // 0x22930
	class section_0505 *GetBones(uint32 Index);                  // 0x229b0
	class shape *GetShape(uint32 Index);                         // 0x229f0
	class section_0c00 *GetSkeleton(uint32 Index);               // 0x22a30
	class section_0d00 *GetMaterial(uint32 Index);               // 0x22a70
	class triangle_groups *GetTriangles(uint32 Index);           // 0x22ab0
	void Read(class section_file &File, uint32 Wanted);          // 0x22d20
	granny_file();                                               // 0x22e40
	~granny_file();                                              // 0x22f90

private:
	uint8 field_0[0xbc];
};

// Texts an object of the file carries: name and value.
section_0f00 *FindObject(granny_file &File, section_0f04 const &Numbers, char const *Name);          // 0x20e50
char const *FindValue(granny_file &File, section_0f00 &Object, char const *Name);                    // 0x20ee0
char const *FindStandardValue(granny_file &File, section_0f04 const &Numbers, char const *Name);     // 0x20f70, of the object __Standard
char const *FindStandardValue(granny_file &File, uint32 Index, char const *Name);                    // 0x20fb0

#endif
