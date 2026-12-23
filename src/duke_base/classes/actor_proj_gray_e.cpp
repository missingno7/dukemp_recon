// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_gray_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_gray = "actor_proj_gray";

void actor_proj_gray_e::touch(colldesc_t *a1)
{
	class_12da78::touch(a1);
}

void actor_proj_gray_e::sub_42770(bool on)
{
	active = on;
	active_changed = true;
}
