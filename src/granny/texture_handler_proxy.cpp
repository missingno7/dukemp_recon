// granny.dll 0x29080-0x292f0: cas::texture_handler_proxy, asks each registered object in turn. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

texture *texture_handler_proxy::Create(void *Source)
{
	texture *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Create(Source);
	return Result;
}

texture *texture_handler_proxy::Open(void *Source, void *Block, void *Context)
{
	texture *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Open(Source, Block, Context);
	return Result;
}

texture *texture_handler_proxy::OpenAs(void *Source, void *Block, void *Format, void *Context)
{
	texture *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->OpenAs(Source, Block, Format, Context);
	return Result;
}

texture *texture_handler_proxy::Convert(void *Source, void *Block, void *Format, void *Context)
{
	texture *Result = 0;
	for (list<texture_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Convert(Source, Block, Format, Context);
	return Result;
}

bool texture_handler_proxy::Register(texture_handler *Handler) { return Handlers.Add(Handler); }

texture_handler_proxy::texture_handler_proxy() {}

texture_handler_proxy::~texture_handler_proxy() {}

}
