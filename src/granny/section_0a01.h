// The parts of the section 0xca5e0a01 of a Granny file: the library does not read them. All names are ours.
#ifndef GRANNY_SECTION_0A01_H
#define GRANNY_SECTION_0A01_H

class section;

class section_0a01_part {                                        // empty
public:
	void Read(section const &Source);                            // 0x22690
	section_0a01_part();                                         // 0x226a0
	~section_0a01_part();                                        // 0x14a0
	void Clear();                                                // 0x14a0
};

#endif
