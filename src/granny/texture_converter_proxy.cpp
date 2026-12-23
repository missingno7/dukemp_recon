// granny.dll 0x29400-0x296a0: cas::texture_converter_proxy, asks each registered object in turn. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

texture_image *texture_converter_proxy::Find(void *From, void *To)
{
	texture_image *Result = 0;
	for (list<texture_converter *>::iterator Item = Converters.Begin(); Item != Converters.End() && !Result; ++Item)
		Result = (*Item)->Find(From, To);
	return Result;
}

texture_image *texture_converter_proxy::Convert(void *From, void *To, void *Source, void *Context)
{
	texture_image *Result = 0;
	for (list<texture_converter *>::iterator Item = Converters.Begin(); Item != Converters.End() && !Result; ++Item)
		Result = (*Item)->Convert(From, To, Source, Context);
	return Result;
}

bool texture_converter_proxy::Register(texture_converter *Converter) { return Converters.Add(Converter); }

texture_converter_proxy::texture_converter_proxy() {}

texture_converter_proxy::~texture_converter_proxy() {}

}
