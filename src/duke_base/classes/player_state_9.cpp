// State 9 of the player: climbs onto an edge. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include <math.h>

void player_state_9_t::enter(actor_player_e *p, int previous)
{
	p->sub_77800(true);
	p->sub_77610(16);
	p->gravity_disabled = false;
	p->sub_77e60(9, 0);
	field_14 = p->get_world_pos();
	field_8.set(0.0f, 0.0f, 0.0f);
	field_4 = 0;
	if (p->field_bd4 && previous != 8 && (p->field_bd4->type & 0x1000000))
		p->sub_776d0(p->field_bd4);
}

void player_state_9_t::leave(actor_player_e *p, int next)
{
	p->sub_776d0(0);
}

void player_state_9_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int edge = -1;
	if (p->field_bd4)
		edge = p->field_bd4->uid;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &edge, sizeof(edge));
	vfs_write(file, &field_14, sizeof(field_14));
}

void player_state_9_t::restore(actor_player_e *p, void *file)
{
	int version;
	int edge;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &edge, sizeof(edge));
	vfs_read(file, &field_14, sizeof(field_14));
	spawn_search("s=%d?u=%d?t=%d", p->sid, edge, 1);
	p->field_bd4 = (object_e *)spawn_search_get();
	spawn_search_stop();
	p->mass.r_position = field_14;
	p->set_transforms_dirty();
}

void player_state_9_t::think(actor_player_e *p)
{
	vec3_t move(0.0f, 0.0f, 0.0f);
	float up_height[4] = { 0.0f, 0.5022f, 0.5044f, 1.0001f };	// in parts of the height
	float up_time[4] = { 0.0f, 0.2777f, 0.4444f, 0.6944f };	// in parts of the animation
	float forward_length[2] = { 0.0f, 0.8879f };
	float forward_time[2] = { 0.6944f, 0.9166f };
	bool done = false;
	vf_16(p);
	vf_17(p);
	p->set_height_scale(1.0f);
	p->sub_77800(true);
	if (p->field_d24[0] && p->field_c10 == 16) {
		float t = (float)skmod_get_anim_parm(p->model_inst, p->field_d24[0], 1) - (float)skmod_get_anim_parm(p->model_inst, p->field_d24[0], 0);
		t = ((float)skmod_get_time() - (float)skmod_get_anim_parm(p->model_inst, p->field_d24[0], 0)) / t;
		if (field_4 == 0) {
			int k = -1;
			for (int i = 0; i < 3 && k == -1; i++) {
				if (t >= up_time[i] && t <= up_time[i + 1])
					k = i;
			}
			if (k == -1) {
				move.set(0.0f, 1.0001f, 0.0f);
				done = true;
				field_4 = 1;
			} else {
				float s = (t - up_time[k]) / (up_time[k + 1] - up_time[k]);
				s = 1.0f - ((float)cos(s * 3.1415927f) + 1.0f) * 0.5f;
				move.set(0.0f, (up_height[k + 1] - up_height[k]) * s + up_height[k], 0.0f);
			}
		} else if (field_4 == 1) {
			int k = -1;
			for (int i = 0; i < 1 && k == -1; i++) {
				if (t >= forward_time[i] && t <= forward_time[i + 1])
					k = i;
			}
			if (k == -1) {
				move.set(0.0f, 0.0f, 0.8879f);
				if (sub_89160(p->model_inst, p->field_d24) <= 0.0f)
					p->sub_775d0(3);
			} else {
				float s = (t - forward_time[k]) / (forward_time[k + 1] - forward_time[k]);
				s = 1.0f - ((float)cos(s * 3.1415927f) + 1.0f) * 0.5f;
				move.set(0.0f, 0.0f, (forward_length[k + 1] - forward_length[k]) * s + forward_length[k]);
			}
			move.rotate(p->mass.c_rotation);
		}
		move *= p->mass.dimensions * 2.0f;
		p->set_delta(move - field_8);
		field_8 = move;
		if (done)
			field_8.set(0.0f, 0.0f, 0.0f);
	}
}

void player_state_9_t::physics(actor_player_e *p)
{
}

void player_state_9_t::vf_16(actor_player_e *p)
{
	if (p->field_df0)
		p->field_df0->command &= ~WPF_FIRE;
	p->sub_77620(1);
}
