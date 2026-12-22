// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/punch_flash_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_punch_flash = "punch_flash";

punch_flash_e::punch_flash_e()
{
	type |= 0x200000;
	field_a14 = 0;
	field_a44 = 0;
	field_a48 = false;
}

punch_flash_e::~punch_flash_e()
{
}

void punch_flash_e::destroy()
{
	entity_t::destroy();
	ci_dec_refs(field_a14);
	if (field_a44) {
		snd_delete(field_a44);
	}
	field_a44 = 0;
}
