// The section 0xca5e0f00 of a Granny file and its parts. All names are ours.
#ifndef GRANNY_SECTION_0F00_H
#define GRANNY_SECTION_0F00_H
#include "granny/array.h"
#include "granny/section.h"

struct section_0f00_data { uint32 Name; };                       // number of a text
struct section_0f02_data { uint32 field_0, Value; };             // Value: number of a text

class section_0f02 {                                             // 0x0c bytes
public:
	uint32 GetValue() const;                                     // 0x21920
	void Read(section const &Source);                            // 0xfff0
	section_0f02();                                              // 0x21980
	~section_0f02();                                             // 0x14a0
	void Clear();                                                // 0x10970

private:
	section_0f02_data const *Data;                               // 0x00
	uint32 Size;                                                 // 0x04, of what follows the first 8 bytes
	void *Rest;                                                  // 0x08
};

class section_0f01 {                                             // 0x0c bytes
public:
	uint32 GetName() const;                                      // 0x10980
	uint32 GetCount() const;                                     // 0x20b10
	section_0f02 *GetPart(uint32 Index);                         // 0x102f0
	void Read(section const &Source);                            // 0x10040
	section_0f01();                                              // 0x10220
	~section_0f01();                                             // 0x10270
	void Clear();                                                // 0x102a0

private:
	section_0f00_data const *Data;                               // 0x00
	array<section_0f02> Parts;                                   // 0x04, section 0xca5e0f06
};

class section_0f00 {                                             // 0x0c bytes
public:
	uint32 GetName() const;                                      // 0x10980
	uint32 GetCount() const;                                     // 0x20b10
	section_0f01 *GetPart(uint32 Index);                         // 0x102f0
	void Read(section const &Source);                            // 0x10320
	section_0f00();                                              // 0x10500
	~section_0f00();                                             // 0x10550
	void Clear();                                                // 0x10580

private:
	section_0f00_data const *Data;                               // 0x00
	array<section_0f01> Parts;                                   // 0x04, section 0xca5e0f05
};

#endif
