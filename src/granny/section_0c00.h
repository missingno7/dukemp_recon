// The section 0xca5e0c00 of a Granny file and its parts. All names are ours.
#ifndef GRANNY_SECTION_0C00_H
#define GRANNY_SECTION_0C00_H
#include "granny/array.h"
#include "granny/section.h"

template <class T> struct tvector3;
typedef tvector3<real32> vector3;                                // no vector_types.h here: the original unit has only the six constants of granny_types.h

struct section_0c0a_data {
	uint32 field_0;
	real32 field_4;
	real32 field_8[3];
	real32 field_14[3];
};

class section_0c08 {                                             // 0x14 bytes
public:
	uint32 Get0() const;                                         // 0x10980, the first number of the data
	uint32 GetCount() const;                                     // 0xf100
	uint32 GetNumber(uint32 Index) const;                        // 0xf110, 0 if there is no such number
	void Read(section const &Source);                            // 0xf140
	section_0c08();                                              // 0xf240
	~section_0c08();                                             // 0x14a0
	void Clear();                                                // 0xf250

private:
	void *Data;                                                  // 0x00
	uint32 FirstCount;                                           // 0x04, section 0xca5e0c05
	uint32 *First;                                               // 0x08
	uint32 SecondCount;                                          // 0x0c, section 0xca5e0c02
	uint32 *Second;                                              // 0x10
};

class section_0c0a {                                             // 4 bytes
public:
	uint32 Get0() const;                                         // 0x10980, the first number of the data
	real32 Get4() const;                                         // 0xf270
	vector3 const &Get8() const;                                 // 0xf290
	vector3 const &Get14() const;                                // 0xf2a0
	void Read(section const &Source);                            // 0xf2b0
	section_0c0a();                                              // 0xf2e0
	~section_0c0a();                                             // 0x14a0
	void Clear();                                                // 0xf2f0

private:
	section_0c0a_data const *Data;                               // 0x00
};

class section_0c03 {                                             // 0x14 bytes
public:
	uint32 Get0() const;                                         // 0x10980, the first number of the data
	section_0c0a *GetPart(uint32 Index);                         // 0xf300
	void Read(section const &Source);                            // 0xf330
	section_0c03();                                              // 0xf510
	~section_0c03();                                             // 0xf560
	uint32 GetCount() const;                                     // 0xf100
	void Clear();                                                // 0x10970

private:
	void *Data;                                                  // 0x00
	uint32 NumberCount;                                          // 0x04, section 0xca5e0c04
	uint32 *Numbers;                                             // 0x08
	array<section_0c0a> Parts;                                   // 0x0c, section 0xca5e0c09
};

class section_0c00 {                                             // 0x10 bytes
public:
	uint32 GetFirstCount() const;                                // 0x25b00
	uint32 GetSecondCount() const;                               // 0x109a0
	section_0c08 *GetFirst(uint32 Index);                        // 0xf590
	section_0c03 *GetSecond(uint32 Index);                       // 0xf5c0
	void Read(section const &Source);                            // 0xf5f0
	section_0c00();                                              // 0xf860
	~section_0c00();                                             // 0xf8a0
	void Clear();                                                // 0xf930

private:
	array<section_0c08> First;                                   // 0x00, section 0xca5e0c07
	array<section_0c03> Second;                                  // 0x08, section 0xca5e0c06
};

#endif
