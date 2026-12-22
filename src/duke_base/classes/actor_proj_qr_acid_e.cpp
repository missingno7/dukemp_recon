// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_qr_acid_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_qr_acid = "actor_proj_qr_acid";

actor_proj_qr_acid_e::actor_proj_qr_acid_e()
{
	field_1040 = 0;
}

actor_proj_qr_acid_e::~actor_proj_qr_acid_e()
{
	field_1040 = 0;
}

void actor_proj_qr_acid_e::destroy()
{
	actor_proj_glopp_e::destroy();
}

void actor_proj_qr_acid_e::init()
{
	field_1044 = false;
	actor_proj_glopp_e::init();
}
