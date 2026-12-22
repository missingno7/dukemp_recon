// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/sprite_explosion_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_sprite_explosion = "sprite_explosion";

sprite_explosion_e::~sprite_explosion_e()
{
}

void sprite_explosion_e::destroy()
{
	entity_t::destroy();
	if (field_144c) {
		ci_dec_refs(field_144c);
	}
	field_144c = 0;
}
