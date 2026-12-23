// State 3 of the player: on the ground and in the air. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/activated_item_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include "game/gen/game_track_e.h"
#include "game/gen/monkey_bar_e.h"
#include <stdlib.h>
#include <math.h>

// Order of the voices in the talks: A, B, C.
static int talks[6][3] = {
	{ 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 }
};

void player_state_3_t::enter(actor_player_e *p, int previous)
{
	p->field_b1c = true;
	p->gravity_disabled = false;
	p->field_bc8 = 0;
	p->field_bcc = 0;
	p->field_bd0 = 0;
	p->field_bd4 = 0;
	if (p->field_df0)
		p->field_df0->draw_enabled = true;
	field_4 = 0.0f;
	field_8 = -1;
	field_c = 0;
	vf_17(p);
}

void player_state_3_t::leave(actor_player_e *p, int next)
{
}

void player_state_3_t::think(actor_player_e *p)
{
	vf_16(p);
	vf_19(p);
	vf_17(p);
	if (p->field_c10 == 7 && p->field_e84[1] - p->get_world_pos()[1] > 300.0f && p->field_c0c != 7 && p->field_c0c != 6 && p->field_c0c != 8)
		p->sub_77620(10);
	if (p->field_e4c.length_squared() > 0.001f)
		p->move_along_ground(p->field_e4c * p->server->loc_tdelta);
	p->field_e78[1] = V_MAX(p->field_e78[1], p->get_world_pos()[1]);
	if (p->field_c0c == 3 && p->field_c10 != 3 || p->field_c0c == 1 && p->field_c10 == 3)
		p->sub_8e900(vec3_t(0.0f, -p->mass.dimensions[1], p->mass.dimensions[2] * -0.5f), vec3_t(0.0f, 0.0f, -1.0f), 0);
	if (p->get_height_scale() < 1.0f) {
		unsigned int type, type_user;
		if (!sub_8a2b0(p, &type, &type_user) && !(type & 0x1000000)) {
			float speed = p->sub_775b0(0);
			p->sub_77610(19);
			if (!sub_8a390(p))
				p->mass.c_rotation.negate();
			vec3_t dir;
			ypr_2_cartes(&dir, p->mass.c_rotation);
			p->move_along_ground(dir * speed * p->server->loc_tdelta);
		}
	}
	vf_18(p);
}

void player_state_3_t::physics(actor_player_e *p)
{
	if (p->sub_775b0(22) <= 0.0f)
		p->apply_gravity();
}

// Sends the server what the player asks for: switches, teleports, ladders, tracks, bars, items and edges.

// Whether the player can use this object: a hint is shown.

bool player_state_3_t::sub_86970(actor_player_e *p, entity_t *e)
{
	bool found = false;
	if (e->type & 0x20) {
		if (((class_1379c8 *)e)->area_active.value) {
			bool inside = ((class_1379c8 *)e)->vf_110(p);
			if ((e->type_user & 0x20) && ((area_switch_e *)e)->vf_115()) {
				found = inside;
			} else if ((e->type_user & 0x80) && !((area_teleport_e *)e)->effect_type) {
				found = inside;
			} else if (e->type_user & 1) {
				if (((game_track_e *)e)->vf_112() == 2) {
					bool loop;
					float y, height;
					bool level = ((game_track_e *)e)->vf_122(p, &y, &height, &loop);
					if (!loop && !level)
						found = inside;
				}
			}
		}
	} else if ((e->type & 2) && (e->type_user & 0x10000)) {
		activated_item_e *item = (activated_item_e *)e;
		if ((!item->activate_once || !item->field_d5c) && item->mass.r_position.dist_squared(p->mass.r_position) < 3600.0f)
			found = true;
	}
	return found;
}
