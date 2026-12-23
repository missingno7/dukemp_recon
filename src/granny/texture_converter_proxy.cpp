// granny.dll 0x29400-0x296a0: cas::texture_converter_proxy, asks each registered object in turn. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

texture_converter *texture_converter_proxy::Find(image_layout const &From, image_layout const &To)
{
	texture_converter *Result = 0;
	for (list<texture_converter *>::iterator Item = Converters.Begin(); Item != Converters.End() && !Result; ++Item)
		Result = (*Item)->Find(From, To);
	return Result;
}

texture_converter *texture_converter_proxy::Convert(image_layout const &From, uint8 const *FromPixels, image_layout const &To, uint8 *ToPixels)
{
	texture_converter *Result = 0;
	for (list<texture_converter *>::iterator Item = Converters.Begin(); Item != Converters.End() && !Result; ++Item)
		Result = (*Item)->Convert(From, FromPixels, To, ToPixels);
	return Result;
}

bool texture_converter_proxy::Register(texture_converter *Converter) { return Converters.Add(Converter); }

texture_converter_proxy::texture_converter_proxy() {}

texture_converter_proxy::~texture_converter_proxy() {}

}
