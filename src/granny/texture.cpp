// granny.dll 0x29b90. File and function names are ours.
#include "granny/texture.h"

void texture::Unload()
{
	Pixels.Exchange(0, false);
}
