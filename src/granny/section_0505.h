// The section 0xca5e0505 of a Granny file: position, rotation and scale of the bones of a skeleton. All names are ours.
#ifndef GRANNY_SECTION_0505_H
#define GRANNY_SECTION_0505_H
#include "granny/array.h"
#include "granny/section.h"

struct section_0506_data {                                       // 0x44 bytes
	uint32 field_0;                                              // 0x00
	real32 Position[3];                                          // 0x04
	real32 Rotation[4];                                          // 0x10
	real32 Scale[9];                                             // 0x20
};

class section_0506 {                                             // 8 bytes
public:
	uint32 GetParent() const;                                    // 0x10980
	real32 const *GetPosition() const;                           // 0x22270
	real32 const *GetRotation() const;                           // 0x22280
	real32 const *GetScale() const;                              // 0x22290
	void Read(section const &Source);                            // 0x222a0
	section_0506();                                              // 0x1490
	~section_0506();                                             // 0x14a0
	void Clear();                                                // 0x14b0

private:
	section_0506_data const *Data;                               // 0x00
	uint32 field_4;                                              // 0x04
};

class section_0505 {                                             // 8 bytes
public:
	uint32 GetCount() const;                                     // 0x25b00
	section_0506 *GetPart(uint32 Index);                         // 0x222d0
	void Read(section const &Source);                            // 0x22300
	section_0505();                                              // 0x224d0
	~section_0505();                                             // 0x22520
	void Clear();                                                // 0x22550

private:
	array<section_0506> Parts;                                   // 0x00, section 0xca5e0508
};

#endif
