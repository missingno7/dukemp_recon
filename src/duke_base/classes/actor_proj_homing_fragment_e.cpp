// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include <math.h>
#include "p3/if_rend.h"
#include "game/gen/actor_proj_homing_fragment_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_homing_fragment = "actor_proj_homing_fragment";

actor_proj_homing_fragment_e::~actor_proj_homing_fragment_e()
{
}

void actor_proj_homing_fragment_e::store_user_state(void *a1)
{
	int v1 = 1;
	actor_proj_prpg_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
}

void actor_proj_homing_fragment_e::restore_user_state(void *a1)
{
	actor_proj_prpg_e::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
}

void actor_proj_homing_fragment_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (field_c08) {
		snd_delete(field_c08);
	}
	field_c08 = 0;
}

void actor_proj_homing_fragment_e::draw(const vec3_t &a1)
{
	actor_proj_prpg_e::draw(a1);
	if (game_module->sub_e6eb0()) {
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_set_projection_type((projection_mode_t)1);
		rend_push_mult(&m, &m);
		rend_line_plain(0xffffff, vec3_t(0.0f, 0.0f, 0.0f), mass.position_velocity);
		rend_pop();
	}
}

void actor_proj_prpg_e::sub_491c0(vec3_t &ypr)
{
	ypr[0] = (float)fmod(ypr[0], 360.0f);
	ypr[1] = (float)fmod(ypr[1], 360.0f);
	if (ypr[0] < 0.0f)
		ypr[0] += 360.0f;
	if (ypr[1] < 0.0f)
		ypr[1] += 360.0f;
	if (ypr[0] > 180.0f)
		ypr[0] -= 360.0f;
	if (ypr[1] > 180.0f)
		ypr[1] -= 360.0f;
}
