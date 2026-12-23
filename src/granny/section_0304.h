// The parts of the section 0xca5e0304 of a Granny file. All names are ours.
#ifndef GRANNY_SECTION_0304_H
#define GRANNY_SECTION_0304_H
#include "granny/section_0f04.h"

struct section_0303_data { uint32 field_0, field_4, field_8; };

class section_0303 {                                             // 0x0c bytes
public:
	uint32 Get8() const;                                         // 0x10990
	uint32 Get0() const;                                         // 0x10980
	uint32 Get4() const;                                         // 0x21920
	uint32 GetRestSize() const;                                  // 0x20b10
	void const *GetRest() const;                                 // 0x109a0
	void Read(section const &Source);                            // 0x21930
	section_0303();                                              // 0x21980
	~section_0303();                                             // 0x14a0
	void Clear();                                                // 0x10970

private:
	section_0303_data const *Data;                               // 0x00
	uint32 Size;                                                 // 0x04, of what follows the first 12 bytes
	void *Rest;                                                  // 0x08
};

class section_0304_part {                                        // 0x10 bytes
public:
	section_0f04 const &GetNumbers() const { return Numbers; }
	uint32 GetCount() const;                                     // 0x109a0
	section_0303 *GetPart(uint32 Index);                         // 0x21990
	void Read(section const &Source);                            // 0x219c0
	section_0304_part();                                         // 0x21b90
	~section_0304_part();                                        // 0x21be0
	void Clear();                                                // 0x21c50

private:
	section_0f04 Numbers;                                        // 0x00
	array<section_0303> Parts;                                   // 0x08, section 0xca5e0305
};

#endif
