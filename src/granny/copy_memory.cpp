// granny.dll 0x2fa60-0x2ff70, one function so far. File and function names are ours.
#include "granny/granny_types.h"

void MemoryCopy(uint8 *To, uint8 const *From, uint32 Size)
{
	while (Size--)
		*To++ = *From++;
}
