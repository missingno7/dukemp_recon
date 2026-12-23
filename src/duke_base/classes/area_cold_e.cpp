// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_cold_e.h"
#include "game/gen/actor_player_e.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/game_module_t.h"

const char *classname_area_cold = "area_cold";

area_cold_e::area_cold_e()
{
	breath_shader = 0;
	breath_delay = 0.0f;
}

area_cold_e::~area_cold_e()
{
}

void area_cold_e::init()
{
	object_e::init();
	breath_shader = mm_precache("shaders/particles/duke_breath.shd");
	memset(breath, 0, sizeof(breath));
	for (int i = 0; i < 8; i++) {
		breath[i].uv0 = vec2_t(0.0f, 0.0f);
		breath[i].uv1 = vec2_t(1.0f, 1.0f);
	}
}

void area_cold_e::destroy()
{
	entity_t::destroy();
	if (breath_shader) {
		ci_dec_refs(breath_shader);
	}
	breath_shader = 0;
}

void area_cold_e::c_handler()
{
	entity_t::c_handler();
	for (int i = 0; i < 8; i++) {
		if (breath[i].size > 0.0f && breath[i].size < 0.5) {
			breath[i].size = V_MIN(0.5f, breath[i].size + (float)server->loc_tdelta * 0.5f);
			breath[i].color = (breath[i].color & 0xffffff) | ((int)((float)sin((0.5f - breath[i].size) * 3.14159265f) * 255.0f) << 24);
			breath[i].pos += vec3_t(0.0f, 40.0f, 0.0f) * (float)server->loc_tdelta;
		} else {
			breath[i].size = 0.0f;
			breath[i].color = 0;
		}
	}
	if (breath_delay < 0.0f) {
		breath_delay = 0.0f;
	} else if (breath_delay > 0.0f) {
		breath_delay = V_MAX(0.0f, breath_delay - (float)server->loc_tdelta);
	}
}

void area_cold_e::vf_111(actor_player_e *player)
{
	if (breath_delay == 0.0f && area_active.value && vf_110(player)) {
		if ((player->type & 2) && (player->type_user & 2) && player->model_enabled && player->model_inst) {
			int bone = skmod_get_bone_index(player->model_inst, "Bip01 Head");
			if (bone > 0) {
				matrix_t transform;
				skmod_get_bone_transform(player->model_inst, bone, &transform);
				for (int i = 0; i < 8; i++) {
					if (!breath[i].color) {
						breath[i].color = 0xffffff;
						breath[i].size = 0.1f;
						breath[i].rotation = (float)(rand() % 360);
						transform.mult_point(&breath[i].pos, vec3_t(0.0f, 5.0f, 10.0f));
						player->mass.axial.matrix.mult_point(&breath[i].pos);
						i = 8;
					}
				}
			}
		}
		breath_delay = 1.5f;
	}
}

void area_cold_e::draw(const vec3_t &camera)
{
	class_1379c8::draw(camera);
	rend_sprite(breath_shader, vec3_t(0.0f, 0.0f, 0.0f), mass.bound_radius, 8, breath, 1.0f, 1.0f, 0, -1.0f);
}
