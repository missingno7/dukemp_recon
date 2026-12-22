// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/area_secret_e.h"
#include "game/gen/game_module_t.h"

const char *classname_area_secret = "area_secret";

area_secret_e::area_secret_e()
{
	type_user |= 8;
	output.assign(PA_output);
	output.set_type(PT_logical);
	regp(&output, "output");
	field_1074 = 0;
}

area_secret_e::~area_secret_e()
{
}

void area_secret_e::destroy()
{
	help_area_e::destroy();
	if (field_1074) {
		snd_delete(field_1074);
	}
	field_1074 = 0;
}
