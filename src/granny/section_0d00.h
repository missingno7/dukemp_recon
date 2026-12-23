// The section 0xca5e0d00 of a Granny file. All names are ours.
#ifndef GRANNY_SECTION_0D00_H
#define GRANNY_SECTION_0D00_H
#include "granny/section.h"
#include "granny/vector_types.h"

struct three_numbers { uint32 E[3]; };

class section_0d00 {                                             // 8 bytes
public:
	bool GetColor(vector4 &Result) const;                        // 0x1300, white and false if the file has none
	bool GetNumbers(uint32 &A, uint32 &B, uint32 &C) const;      // 0x1380
	void Read(section const &Source);                            // 0x13d0
	section_0d00();                                              // 0x1490
	~section_0d00();                                             // 0x14a0, empty; LINK folded the other empty functions onto it
	void Clear();                                                // 0x14b0

private:
	real32 const *Color;                                         // 0x00, section 0xca5e0d02
	three_numbers const *Numbers;                                // 0x04, section 0xca5e0d03
};

#endif
