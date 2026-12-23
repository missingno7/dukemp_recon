// granny.dll 0x29080-0x292f0: cas::texture_handler_proxy, asks each registered object in turn. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

texture_handler *texture_handler_proxy::Find(texture_data const &Source)
{
	texture_handler *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Find(Source);
	return Result;
}

texture_handler *texture_handler_proxy::GetLayout(texture_data const &Source, void const *Data, image_layout &Layout)
{
	texture_handler *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->GetLayout(Source, Data, Layout);
	return Result;
}

texture_handler *texture_handler_proxy::GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout)
{
	texture_handler *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->GetLayoutAs(Source, Data, Wanted, Layout);
	return Result;
}

texture_handler *texture_handler_proxy::Convert(texture_data const &Source, void const *Data, image_layout const &Wanted, void *To)
{
	texture_handler *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Convert(Source, Data, Wanted, To);
	return Result;
}

bool texture_handler_proxy::Register(texture_handler *Handler) { return Handlers.Add(Handler); }

texture_handler_proxy::texture_handler_proxy() {}

texture_handler_proxy::~texture_handler_proxy() {}

}
