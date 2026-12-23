// granny.dll 0x29b80-0x29d60. File and function names are ours.
#include "granny/texture.h"

bool texture::HasAlpha() const
{
	return Layout.Bits[3] > 0;
}

void texture::Unload()
{
	Pixels.Exchange(0, false);
}

texture::texture() : Name("<null texture>"), field_64(0), field_68(false), IsNull(true) {}

texture::texture(string const &NewName, string const &NewFileName, string const &NewDescription, image_layout const &NewLayout, texture_data const &NewData,
	owned_pointer<uint8> &NewPixels)
	: Name(NewName), FileName(NewFileName), Description(NewDescription), Layout(NewLayout), Data(NewData), Pixels(NewPixels), field_64(0), field_68(false), IsNull(false)
{
}

texture::~texture() {}
