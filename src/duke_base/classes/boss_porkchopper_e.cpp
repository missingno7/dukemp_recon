// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/game_module_t.h"

const char *classname_boss_porkchopper = "boss_porkchopper";

void boss_porkchopper_e::touch(colldesc_t *a1)
{
	actor_mover_e::touch(a1);
}
