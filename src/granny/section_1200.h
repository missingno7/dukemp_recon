// The section 0xca5e1200 of a Granny file and its parts. All names are ours.
#ifndef GRANNY_SECTION_1200_H
#define GRANNY_SECTION_1200_H
#include "granny/array.h"
#include "granny/section.h"

struct section_1202_data { uint32 field_0, field_4, field_8; };

class section_1202 {                                             // 0x0c bytes
public:
	void Read(section const &Source);                            // 0x10920
	section_1202();                                              // 0x21980
	~section_1202();                                             // 0x14a0
	void Clear();                                                // 0x10970
	uint32 Get0() const;                                         // 0x10980
	uint32 Get8() const;                                         // 0x10990

private:
	section_1202_data const *Data;                               // 0x00
	uint32 Size;                                                 // 0x04, of what follows the first 12 bytes
	void *Rest;                                                  // 0x08
};

class section_1204 {                                             // 0x0c bytes
public:
	uint32 Get0() const;                                         // 0x10980
	uint32 Get8() const;                                         // 0x10990
	uint32 GetRestSize() const;                                  // 0x20b10
	void const *GetRest() const;                                 // 0x109a0
	void Read(section const &Source);                            // 0x109b0
	section_1204();                                              // 0x21980
	~section_1204();                                             // 0x14a0
	void Clear();                                                // 0x10970

private:
	section_1202_data const *Data;                               // 0x00
	uint32 Size;                                                 // 0x04
	void *Rest;                                                  // 0x08
};

class section_1200 {                                             // 0x10 bytes
public:
	void Read(section const &Source);                            // 0x10a00
	section_1200();                                              // 0x10ca0
	~section_1200();                                             // 0x10cf0
	void Clear();                                                // 0x10d80
	uint32 GetSecondCount() const;                               // 0x109a0
	section_1204 *GetSecond(uint32 Index);                       // 0x21990

private:
	array<section_1202> First;                                   // 0x00, section 0xca5e1201
	array<section_1204> Second;                                  // 0x08, section 0xca5e1203
};

#endif
