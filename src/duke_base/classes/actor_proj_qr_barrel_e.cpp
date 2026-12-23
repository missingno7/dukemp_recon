// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_qr_barrel_e.h"
#include "game/gen/actor_proj_pbomb_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_qr_barrel = "actor_proj_qr_barrel";

actor_proj_qr_barrel_e::actor_proj_qr_barrel_e()
{
}

void actor_proj_qr_barrel_e::init()
{
	actor_proj_pbomb_e::init();
	mass.coll_matcher.deny_superset(2, 0x4000, false);
	mass.stop_matcher.deny_superset(2, 0x4000, false);
	mass.dimensions[0] = 50.0f;
	mass.dimensions[1] = 50.0f;
	mass.dimensions[2] = 50.0f;
	field_c44 = false;
}

actor_proj_qr_barrel_e::~actor_proj_qr_barrel_e()
{
}

// The linker folded this copy with actor_proj_pbomb_e::destroy (0x4fe60).
void actor_proj_qr_barrel_e::destroy()
{
	class_12da78::destroy();
	if (field_c38) {
		snd_delete(field_c38);
	}
	field_c38 = 0;
}

void actor_proj_qr_barrel_e::c_handler()
{
	class_12da78::c_handler();
	if (field_bfc == true) {
		sub_4b220();
	}
}

void actor_proj_qr_barrel_e::touch(colldesc_t *desc)
{
	if (!field_c44) {
		actor_proj_pbomb_e::touch(desc);
		vf_132();
	}
}

void actor_proj_qr_barrel_e::physics()
{
	if (!field_c44) {
		actor_proj_pbomb_e::physics();
	}
}

void actor_proj_qr_barrel_e::draw(const vec3_t &camera)
{
	actor_proj_pbomb_e::draw(camera);
}
