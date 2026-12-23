// granny.dll 0x1f010-0x1f280: cas::motion_handler_proxy, asks each registered object in turn. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

motion_handler *motion_handler_proxy::Find(uint32 Kind)
{
	motion_handler *Result = 0;
	for (list<motion_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Find(Kind);
	return Result;
}

motion *motion_handler_proxy::Open(uint32 Kind, uint32 Size, void const *Data)
{
	motion *Result = 0;
	for (list<motion_handler *>::iterator Item = Handlers.Begin(); Item != Handlers.End() && !Result; ++Item)
		Result = (*Item)->Open(Kind, Size, Data);
	return Result;
}

bool motion_handler_proxy::Register(motion_handler *Handler) { return Handlers.Add(Handler); }

motion_handler_proxy::motion_handler_proxy() {}

motion_handler_proxy::~motion_handler_proxy() {}

}
