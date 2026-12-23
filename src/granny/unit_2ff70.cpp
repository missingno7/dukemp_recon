// granny.dll 0x2ff70-0x30060: a file of the library without functions, between text.cpp and s3_decoder.cpp. PROVEN: the six constants of the common header, one pointer
// (0x6f3c4) and the record it points to (0x75fb0, 49 to 56 bytes, all zero). Nothing in the DLL refers to the pointer. The file name and all other names are ours.
#include "granny/granny_types.h"

struct record_75fb0 {
	uint32 field_00[14];
};

static record_75fb0 Record;                                      // 0x75fb0
record_75fb0 *field_6f3c4 = &Record;                             // 0x6f3c4
