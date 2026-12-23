// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_actor_proj_glopp = "actor_proj_glopp";

static int def_type = 0;
static bool def_silent = false;
static int def_replicate = 0;

evalue_def_t actor_proj_glopp_e::evd_type = { actor_model_e::last_evalue_def(), "type", 0, &def_type, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_proj_glopp_e, type), -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_proj_glopp_e::evd_silent = { &actor_proj_glopp_e::evd_type, "silent", 0, &def_silent, ET_BOOL, 0x0, 1, -1, offsetof(actor_proj_glopp_e, silent), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_proj_glopp_e::evd_replicate = { &actor_proj_glopp_e::evd_silent, "replicate", 0, &def_replicate, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_proj_glopp_e, replicate), -1, -1, 0, ME_INT, 0 };

skmod_model_t *actor_mover_e::sub_3e3e0(const char *shader, const char *path)
{
	return skmod_alloc(path, &shader, 1);
}

void actor_proj_glopp_e::c_handler()
{
	class_12da78::c_handler();
	if (field_103c == true) {
		field_103c = false;
		sub_3e440();
	}
	if (field_d6c > 0.0f)
		field_d6c -= frame_time;
	particles.origin = get_world_pos();
	particles.radius_squared = 100.0f;
	particles.update(server);
	sub_3e990();
	if (!field_c40) {
		if (field_103d && !pending_signal) {
			if (!(sounds.playing() && type == 2) && !replicated)
				srv_kill(server, this);
		}
		frame_time = (float)server->loc_tdelta;
		if (type == 0) {
			field_d44 -= frame_time;
			if (field_d44 < 0.0f) {
				sub_3e9f0();
				return;
			}
		}
		sub_3f7d0();
		if (field_c70) {
			mass.r_position = field_c70->position;
			set_transforms_dirty();
			if (sub_3fbd0(field_c70) > 8.0f)
				on_ground = true;
			else
				on_ground = false;
		}
	}
}

void actor_proj_glopp_e::store_user_state(void *a1)
{
	int v1 = 1;
	class_12d858::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_c70, 4);
	if (field_c70) {
		vfs_write(a1, field_c70, 136);
	}
}

void actor_proj_glopp_e::sub_3faa0(const glopp_hit_t *a1)
{
	float radius = sub_3fbd0(a1);
	spawn_search("s=%d?t=%d", sid, 2);
	class_137000 *v1 = (class_137000 *)spawn_search_get();
	while (v1) {
		if (v1->mass.physics
			&& a1->position[1] - 5.0f <= v1->get_world_pos()[1] + v1->mass.dimensions[1]
			&& a1->position[1] + 5.0f >= v1->get_world_pos()[1] - v1->mass.dimensions[1]) {
			const vec3_t &pos = v1->get_world_pos();
			float dx = pos[0] - a1->position[0];
			float dz = pos[2] - a1->position[2];
			if ((float)sqrt(dx * dx + dz * dz) <= radius + v1->mass.dimensions[0])
				v1->vf_102(3, damage, vec3_t(0.0f, 0.0f, 0.0f), this, sub_398a0());
		}
		v1 = (class_137000 *)spawn_search_get();
	}
	spawn_search_stop();
}
