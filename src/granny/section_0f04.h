// The section 0xca5e0f04 of a Granny file: a copied row of numbers. All names are ours.
#ifndef GRANNY_SECTION_0F04_H
#define GRANNY_SECTION_0F04_H
#include "granny/array.h"
#include "granny/section.h"

class section_0f04 {                                             // 8 bytes
public:
	uint32 GetCount() const;                                     // 0x25b00
	uint32 GetNumber(uint32 Index) const;                        // 0xfd70, 0 if there is no such number
	void Read(section const &Source);                            // 0xfda0
	section_0f04();                                              // 0xfe50
	~section_0f04();                                             // 0xfeb0
	void Clear();                                                // 0xfec0

private:
	array<uint32> Numbers;                                       // 0x00
};

#endif
