// granny.dll 0x2f460-0x2f590: filling memory. The file name is ours.
#include "granny/array.h"

void MemorySet(void *To, uint8 Value, uint32 Size)
{
	uint8 *At = (uint8 *)To;
	while (Size--) {
		*At++ = Value;
	}
}
