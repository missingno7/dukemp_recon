// State 11 of the player: uses a switch or an item. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/activated_item_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/area_switch_e.h"
#include "game/gen/class_138490.h"
#include "game/gen/actor_weap_base_e.h"

void player_state_11_t::enter(actor_player_e *p, int previous)
{
	p->sub_77800(true);
	field_4 = false;
	if (p->field_bc8) {
		vec3_t pos;
		pos = p->field_bc8->get_world_pos();
		pos[1] = 0.0f;
		if (p->field_b20)
			p->field_b20->vf_123(&pos);
		p->field_bec = pos;
		vec3_t dir;
		dir = p->field_bec - p->get_world_pos();
		dir[1] = 0.0f;
		if (dir.length() > 5.0f) {
			vec3_normalize(&dir);
			cartes_2_ypr(&p->mass.c_rotation, dir);
		}
		p->sub_77620(1);
	}
}

// The linker folded this copy with player_state_0_t::leave (0xee2f0).
void player_state_11_t::leave(actor_player_e *p, int next)
{
}

void player_state_11_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int target;
	if (p->field_bc8)
		target = p->field_bc8->uid;
	else
		target = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->field_bec, sizeof(p->field_bec));
	vfs_write(file, &target, sizeof(target));
}

void player_state_11_t::restore(actor_player_e *p, void *file)
{
	int version;
	int target;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->field_bec, sizeof(p->field_bec));
	vfs_read(file, &target, sizeof(target));
	spawn_search("s=%d?u=%d", p->sid, target);
	p->field_bc8 = (object_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_11_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t pos(p->get_world_pos()[0], 0.0f, p->get_world_pos()[2]);
	area_switch_e *button = 0;
	activated_item_e *item = 0;
	vf_16(p);
	vf_17(p);
	p->set_height_scale(1.0f);
	p->sub_78170(p->field_bc8);
	if (!field_4 && p->field_c1c != 6 && p->field_c1c != 7 && p->field_c1c != 8 && p->field_c1c != 9) {
		vec3_t step;
		vec3_t dir;
		vec3_t dest;
		step = p->mass.c_rotation;
		ypr_2_cartes(&step, step);
		step *= p->sub_775b0(0);
		step *= V_MIN(0.1f, dt);
		p->sub_77620(1);
		float dist = (p->field_bec - pos).length();
		if (!(dist <= 5.0f) && (dest = pos + step, !((pos - dest).length_squared() >= (pos - p->field_bec).length_squared()))) {
			p->sub_77610(3);
			p->move_along_ground(step);
		} else {
			p->sub_77610(1);
			if (dist + step.length() > 5.0f) {
				step.normalize();
				step *= dist;
				p->move_along_ground(step);
			}
			dir = p->field_bc8->get_world_pos() - p->get_world_pos();
			dir[1] = 0.0f;
			vec3_normalize(&dir);
			p->mass.axial.inverse.mult_vector(&dir, dir);
			if (dir[0] <= 0.0f) {
				if (sub_87b70(p))
					p->sub_77620(8);
				else
					p->sub_77620(6);
			} else {
				if (sub_87b70(p))
					p->sub_77620(9);
				else
					p->sub_77620(7);
			}
		}
	} else {
		if ((p->field_bc8->type & 0x20) && (p->field_bc8->type_user & 0x20)) {
			button = (area_switch_e *)p->field_bc8;
			button->vf_113(0);
			button->vf_114(0);
		} else if ((p->field_bc8->type & 2) && (p->field_bc8->type_user & 0x10000)) {
			item = (activated_item_e *)p->field_bc8;
		}
		if (field_4) {
			if (button && button->switch_type == 0) {
				if (p->field_e00 & PI_UP) {
					skmod_set_anim_parm(p->model_inst, p->field_c60[0], 2, 0.0);
					button->vf_113(1);
					button->vf_114(1);
				} else {
					skmod_set_anim_parm(p->model_inst, p->field_c60[0], 2, 1.0);
				}
			}
			if (sub_89160(p->model_inst, p->field_c60) <= 0.0f) {
				p->field_bc8 = 0;
				p->sub_775d0(3);
			}
		} else {
			float delay = sub_87b70(p) ? 0.45f : 0.55f;
			float start = skmod_get_anim_parm(p->model_inst, p->field_c60[0], 0);
			if (!field_4 && skmod_get_time() - start >= delay) {
				if (button) {
					button->vf_113(1);
					button->vf_114(0);
				} else {
					item->vf_129(p);
				}
				field_4 = true;
			}
		}
	}
}

// The linker folded this copy with player_state_0_t::physics (0x7fa10).
void player_state_11_t::physics(actor_player_e *p)
{
	p->apply_gravity();
}

void player_state_11_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (!field_4 && p->field_c1c != 6 && p->field_c1c != 7 && p->field_c1c != 8 && p->field_c1c != 9) {
		if (desc->field_34 && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
			((class_137000 *)desc->entity)->vf_102(0, 100000.0f, p->vf_100(), p, p);
	}
}

// The linker folded this copy with player_state_0_t::vf_16 (0x87b50).
void player_state_11_t::vf_16(actor_player_e *p)
{
	if (p->field_df0)
		p->field_df0->command &= ~WPF_FIRE;
}

bool player_state_11_t::sub_87b70(actor_player_e *p)
{
	bool result = false;
	if (p && p->field_bc8 && (p->field_bc8->type & 0x20) && (p->field_bc8->type_user & 0x20))
		result = ((area_switch_e *)p->field_bc8)->animation_type == 1;
	return result;
}
