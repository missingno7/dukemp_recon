// The entry 0xca5e0102 of a Granny file: seven texts, a position and a matrix. All names are ours.
#ifndef GRANNY_FILE_ORIGIN_H
#define GRANNY_FILE_ORIGIN_H
#include "granny/granny_string.h"
#include "granny/section.h"
#include "granny/vector_types.h"

struct section_1000_data { uint32 Texts[4]; };                   // numbers of texts
struct section_1001_data { uint32 Texts[3]; };
struct section_1002_data {
	real32 Origin[3];                                            // 0x00
	real32 Axes[9];                                              // 0x0c
};

class file_origin {                                              // 0x4c bytes
public:
	vector3 const &GetOrigin() const;                            // 0x211f0
	matrix3 const &GetAxes() const;                              // 0x21200
	void Read(section const &Source);                            // 0x21210
	file_origin();                                               // 0x21350
	~file_origin();                                              // 0x21410

private:
	void Read1000(section const &Source);                        // 0x214a0
	void Read1001(section const &Source);                        // 0x21510

	string field_0, field_4, field_8, field_c;                   // 0x00, section 0xca5e1000
	string field_10, field_14, field_18;                         // 0x10, section 0xca5e1001
	vector3 Origin;                                              // 0x1c, section 0xca5e1002
	matrix3 Axes;                                                // 0x28
};

#endif
