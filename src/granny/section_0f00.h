// The section 0xca5e0f00 of a Granny file and its parts. All names are ours.
#ifndef GRANNY_SECTION_0F00_H
#define GRANNY_SECTION_0F00_H
#include "granny/array.h"
#include "granny/section.h"

class section_0f02 {                                             // 0x0c bytes
public:
	void Read(section const &Source);                            // 0xfff0
	section_0f02();                                              // 0x21980
	~section_0f02();                                             // 0x14a0
	void Clear();                                                // 0x10970

private:
	void *Data;                                                  // 0x00
	uint32 Size;                                                 // 0x04, of what follows the first 8 bytes
	void *Rest;                                                  // 0x08
};

class section_0f01 {                                             // 0x0c bytes
public:
	void Read(section const &Source);                            // 0x10040
	section_0f01();                                              // 0x10220
	~section_0f01();                                             // 0x10270
	void Clear();                                                // 0x102a0

private:
	void *Data;                                                  // 0x00
	array<section_0f02> Parts;                                   // 0x04, section 0xca5e0f06
};

class section_0f00 {                                             // 0x0c bytes
public:
	uint32 GetCount() const;                                     // 0x20b10
	section_0f01 *GetPart(uint32 Index);                         // 0x102f0
	void Read(section const &Source);                            // 0x10320
	section_0f00();                                              // 0x10500
	~section_0f00();                                             // 0x10550
	void Clear();                                                // 0x10580

private:
	void *Data;                                                  // 0x00
	array<section_0f01> Parts;                                   // 0x04, section 0xca5e0f05
};

#endif
