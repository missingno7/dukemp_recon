// The parts of the section 0xca5e0b01 of a Granny file. All names are ours.
#ifndef GRANNY_SECTION_0B01_H
#define GRANNY_SECTION_0B01_H
#include "granny/section_0f04.h"

class section_0b01_part {                                        // 8 bytes
public:
	section_0f04 const &GetNumbers() const { return Numbers; }
	void Read(section const &Source);                            // 0x21730
	section_0b01_part();                                         // 0x217d0
	~section_0b01_part();                                        // 0x21820
	void Clear();                                                // 0x14a0

private:
	section_0f04 Numbers;                                        // 0x00
};

#endif
