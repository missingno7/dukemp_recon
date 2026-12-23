// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_plasma = "actor_proj_plasma";

// Moves the sparks of the trail and starts new ones at the position of the projectile.
#define PACK_COLOR(r, g, b, a) (((((((a) << 8) | (r)) << 8) | (g)) << 8) | (b))	// name ours; every argument is evaluated once per use, as in monst_ratoid3_e

void actor_proj_plasma_e::sub_4de20()
{
	field_17f8 -= (float)server->loc_tdelta;
	for (int i = 0; i < 64; i++) {
		if (!field_27b8 && field_17f8 <= 0.0f && !field_cf4[i].color) {
			field_cf4[i].pos = get_world_pos() + vec3_t(0.0f, (float)(rand() % 10 - 5), 0.0f);
			field_cf4[i].size = (rand() % 100) * 0.01f + 2.5f;
			field_cf4[i].color = 0xffffffff;
			field_cf4[i].uv0.set(0.0f, 0.0f);
			field_cf4[i].uv1.set(1.0f, 1.0f);
			if (game_module->sub_e8030() >= 2)
				field_17f8 = 0.012f;
			else if (game_module->sub_e8030() >= 1)
				field_17f8 = 0.025f;
			else
				field_17f8 = 0.05f;
		} else {
			field_cf4[i].pos[1] += (float)server->loc_tdelta * 25.0f;
			field_cf4[i].size -= (float)server->loc_tdelta * 1.6f;
			if (field_cf4[i].size <= 1.5f) {
				field_cf4[i].color = 0;
			} else {
				float v5 = (field_cf4[i].size - 1.5f) * 0.5f;
				field_cf4[i].color = PACK_COLOR((char)(v5 * 255.0f), (char)(v5 * 255.0f), (char)(v5 * 255.0f), (char)(v5 * 255.0f));
			}
		}
	}
}

void actor_proj_plasma_e::draw(const vec3_t &a1)
{
	if (!field_bdc && field_27d0 <= 0) {
		actor_model_e::draw(a1);
		switch (field_be0) {
		case 0:
			sub_4e8f0();
			sub_4ead0();
			sub_4e6b0();
			return;
		case 1:
			sub_4ecc0();
			sub_4eb30();
			sub_4ebf0();
			return;
		case 2:
			sub_4ebf0();
			return;
		default:
			return;
		}
	}
}
