// granny.dll 0x1f010-0x1f280: cas::motion_handler_proxy, asks each registered object in turn. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

motion *motion_handler_proxy::Create(void *Source)
{
	motion *Result = 0;
	for (list<motion_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Create(Source);
	return Result;
}

motion *motion_handler_proxy::Open(void *Source, void *Block, void *Context)
{
	motion *Result = 0;
	for (list<motion_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Open(Source, Block, Context);
	return Result;
}

bool motion_handler_proxy::Register(motion_handler *Handler) { return Handlers.Add(Handler); }

motion_handler_proxy::motion_handler_proxy() {}

motion_handler_proxy::~motion_handler_proxy() {}

}
