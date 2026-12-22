// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/key_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_key = "key";

static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static int def_key_type = 0;

evalue_def_t key_e::evd_key_type = { actor_model_e::last_evalue_def(), "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(key_e, key_type), -1, -1, 0, ME_INT, (void *)enum_key_type };

key_e::key_e()
{
	key_type = def_key_type;
	field_cb4 |= 2;
	gravity_disabled = true;
}

int key_e::vf_146()
{
	return -5609882;
}

key_e::~key_e()
{
}
