// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_laser_bolt_e.h"
#include "game/gen/class_12da78.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_laser_bolt = "actor_proj_laser_bolt";

void actor_proj_laser_bolt_e::store_user_state(void *a1)
{
	int v1 = 1;
	class_12d858::store_user_state(a1);
	vfs_write(a1, &v1, 4);
}

void actor_proj_laser_bolt_e::restore_user_state(void *a1)
{
	class_12d858::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
}

actor_proj_laser_bolt_e::actor_proj_laser_bolt_e()
{
	field_bc0 = 10.0f;
	field_c64 = 0;
	field_c68 = 50.0f;
	field_c6c = 0.1f;
	field_c70 = 0.1f;
	field_c74 = 0;
	field_ca8 = false;
	field_cac = 0;
	field_d88 = 0;
	field_db0 = false;
	field_dcc = 0;
}

actor_proj_laser_bolt_e::~actor_proj_laser_bolt_e()
{
}

void actor_proj_laser_bolt_e::destroy()
{
	class_12da78::destroy();
	if (field_c64) {
		ci_dec_refs(field_c64);
	}
	field_c64 = 0;
	if (field_d88) {
		ci_dec_refs(field_d88);
	}
	field_d88 = 0;
	if (field_cac) {
		snd_delete(field_cac);
	}
	field_cac = 0;
}

void actor_proj_laser_bolt_e::physics()
{
	actor_mover_e::physics();
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
}
