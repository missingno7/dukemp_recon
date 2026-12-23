// granny.dll 0x292f0-0x29400: cas::texture_handler. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

texture *texture_handler::OpenAs(void *Source, void *Block, void *Format, void *Context) { return Open(Source, Block, Context); }

}
