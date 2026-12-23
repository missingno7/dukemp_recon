// granny.dll 0x292f0-0x29400: cas::texture_handler. The file name is inferred from the class (RTTI).
#include "granny/handlers.h"

namespace cas {

texture_handler *texture_handler::GetLayoutAs(texture_data const &Source, void const *Data, image_layout const &Wanted, image_layout &Layout)
{
	return GetLayout(Source, Data, Layout);
}

}
