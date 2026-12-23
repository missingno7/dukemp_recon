// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/menu_command.h"
#include "game/gen/monst_ratoid3_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_proj_glopp_e.h"
#include <stdlib.h>

const char *classname_monst_ratoid3 = "monst_ratoid3";

monst_ratoid3_e::monst_ratoid3_e()
{
	field_ee8 = 0;
}

void monst_ratoid3_e::init()
{
	class_12a088::init();
	field_eec = false;
}

void monst_ratoid3_e::destroy()
{
	if (field_ee8) {
		srv_kill(server, field_ee8);
		field_ee8 = 0;
	}
	class_12a088::destroy();
}

void monst_ratoid3_e::c_handler()
{
	class_12a088::c_handler();
}

static __inline void set_direction(object_e *e, const vec3_t &direction) { cartes_2_ypr(&e->mass.c_rotation, direction); }

void monst_ratoid3_e::sub_27d00()
{
	if (!field_eec && death_type != 3) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		for (int i = 0; i < 3; i++) {
			if (i == 1)
				direction *= -1.0f;
			else if (i == 2)
				direction.set(0.0f, 1.0f, 0.0f);
			entity_t *spawned = srv_spawn_entity(server, classname_actor_proj_glopp, 0);
			if (spawned && (spawned->type & 2) && (spawned->type_user & 0x400)) {
				actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)spawned;
				glopp->mass.r_position = get_world_pos();
				set_direction(glopp, direction);
				glopp->field_c38 = (rand() & 0x80) + 150.0f;
				glopp->field_c3c = (rand() & 0x80) + 150.0f;
				glopp->field_c34 = 10.0f;
				glopp->init();
				glopp->damage = damage_ranged;
				glopp->sub_39000(this, 10.0f, true, false);
			}
		}
		field_eec = true;
	}
}

entity_t *monst_ratoid3_e::vf_214()
{
	int v1 = rand();
	if ((v1 & 127) >= 100) {
		return srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
	} else {
		if ((v1 & 127) >= 60) {
			return srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade");
		} else {
			return srv_spawn_script(server, "scripts/proj/mgrenade.sc", "homing-grenade");
		}
	}
}

void monst_ratoid3_e::vf_215()
{
	srv_kill(server, srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/vgrenade.sc", "hover-grenade"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/mgrenade.sc", "homing-grenade"));
}

void monst_ratoid3_e::vf_194(bool a1)
{
	class_12b838::vf_194(a1);
	if (flags.gibbed) {
		sub_27d00();
	}
}

void monst_ratoid3_e::set_alpha(float a1)
{
	class_12b838::set_alpha(a1);
	if (death_type != 10 && model_inst) {
		skmod_set_color(model_inst, skmod_get_part_index(model_inst, "pack"), (((((((int)((a1 * 255.0f)) << 8) | (int)((a1 * 255.0f))) << 8) | (int)((a1 * 255.0f))) << 8) | (int)((a1 * 255.0f))));
	}
}

void monst_ratoid3_e::store_user_state(void *a1)
{
	int v1 = 1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_eec, 1);
	class_12a088::store_user_state(a1);
}

void monst_ratoid3_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_eec, 1);
	class_12a088::restore_user_state(a1);
}
