// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_bullet_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_bullet = "actor_proj_bullet";

actor_proj_bullet_e::~actor_proj_bullet_e()
{
}

void actor_proj_bullet_e::destroy()
{
	if (field_be8) {
		snd_delete(field_be8);
	}
	field_be8 = 0;
	if (field_c38) {
		ci_dec_refs(field_c38);
	}
	field_c38 = 0;
}

void actor_proj_bullet_e::c_handler()
{
	class_12da78::c_handler();
	sub_3a9c0();
	if (field_b24 >= field_b20) {
		vf_136();
	}
}

void actor_proj_bullet_e::touch(colldesc_t *a1)
{
	class_12da78::touch(a1);
}
