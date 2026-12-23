// State 6 of the player: on a ladder. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/actor_weap_pcannon_e.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/class_138490.h"

void player_state_6_t::enter(actor_player_e *p, int previous)
{
	p->sub_77800(true);
	p->field_b1c = true;
	p->field_e90.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
	field_4 = false;
}

void player_state_6_t::leave(actor_player_e *p, int next)
{
	p->field_e90.set(0.0f, 0.0f, 0.0f);
	p->set_transforms_dirty();
}

void player_state_6_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	int ladder;
	if (p->field_bcc)
		ladder = p->field_bcc->uid;
	else
		ladder = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &ladder, sizeof(ladder));
}

void player_state_6_t::restore(actor_player_e *p, void *file)
{
	int version;
	int ladder;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &ladder, sizeof(ladder));
	spawn_search("s=%d?u=%d?t=%d?g=%d", p->sid, ladder, 0x20, 0x40);
	p->field_bcc = (area_ladder_e *)spawn_search_get();
	spawn_search_stop();
}

void player_state_6_t::think(actor_player_e *p)
{
	bool down = false;
	vf_16(p);
	p->set_height_scale(1.0f);
	if (!p->field_bcc)
		return;
	p->field_bcc->field_afc = p->server->loc_time;
	if (p->on_ground && (p->field_e00 & PI_DOWN))
		down = true;
	bool inside = p->field_bcc->vf_110(p);
	if (!down && inside) {
		if (p->field_b20) {
			vec3_t rotation;
			bool forward = p->field_b20->vf_114(p, &rotation);
			switch (p->field_bcc->type) {
			case 0:
				if (p->field_b20->vf_115(p)) {
					if (forward)
						p->field_e90[1] = -90.0f;
					else
						p->field_e90[1] = 90.0f;
				} else {
					if (!forward)
						p->field_e90[1] = -90.0f;
					else
						p->field_e90[1] = 90.0f;
				}
				p->set_transforms_dirty();
				break;
			case 2:
				rotation[1] -= 180.0f;
			case 1:
				p->mass.c_rotation = rotation;
				break;
			}
			p->set_transforms_dirty();
		}
		if (field_4 && p->field_bcc->type && p->field_bcc->top_type == 1) {
			tmatcher_t matcher;
			vec3_t from, to, end;
			matcher.reset_rules(false);
			matcher.accept_superset(2, 0x20, true);
			matcher.accept_superset(0x100, 0, true);
			from.set(0.0f, p->mass.dimensions[1] + 0.1f, 0.0f);
			to.set(0.0f, p->mass.dimensions[1] + 0.1f, p->mass.dimensions[2] * 2.0f);
			p->mass.axial.matrix.mult_point(&from);
			p->mass.axial.matrix.mult_point(&to);
			if (!phys_ray_collide(p->server, from, to, &end, &matcher, &matcher)) {
				vec3_t size;
				size = p->mass.dimensions;
				size[1] *= 0.5f;
				matcher.reset_rules(false);
				matcher.accept_superset(0x100, 0, true);
				from.set(0.0f, p->mass.dimensions[1] * 0.5f, 0.0f);
				to.set(0.0f, p->mass.dimensions[1] * 0.5f, p->mass.dimensions[2] * 2.0f);
				p->mass.axial.matrix.mult_point(&from);
				p->mass.axial.matrix.mult_point(&to);
				if (phys_bound_collide(p->server, from, to, size, &end, &matcher, &matcher)) {
					// Error of the original: the node is not the description, get_data() is missing.
					colldesc_t *desc = (colldesc_t *)phys_collide_history(p->server)->get_first();
					if (desc) {
						p->field_bd4 = (object_e *)desc->entity;
						p->sub_775d0(8);
					}
				}
			}
		}
	} else {
		p->sub_775d0(3);
		p->field_bcc = 0;
		if (p->field_c10 == 9)
			p->sub_77610(1);
	}
}

void player_state_6_t::physics(actor_player_e *p)
{
}

// The movement on the ladder.
void player_state_6_t::vf_16(actor_player_e *p)
{
	vec3_t move(0.0f, 0.0f, 0.0f);
	double dt = p->server->loc_tdelta;
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	p->sub_77610(9);
	p->sub_77620(1);
	vec3_t view, range[2];
	move = sub_87fd0(p, false, &view);
	if (move.length_squared() > 0.001) {
		p->mass.c_rotation = move;
		p->mass.c_rotation.normalize();
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
	}
	field_4 = false;
	vec3_t top;
	top = vec3_t(0.0f, p->mass.dimensions[1], 0.0f);
	top[1] += p->get_world_pos()[1];
	if (p->field_bcc) {
		p->field_bcc->get_range(&range[0], &range[1]);
		p->field_bcc->update_transforms();
		p->field_bcc->mass.axial.matrix.mult_point(&range[1]);
		if (top[1] >= range[1][1])
			field_4 = true;
	}
	move.set(0.0f, 0.0f, 0.0f);
	if (p->field_df0 && !(p->field_df0->status & 4)) {
		if (!(input & PI_LOOK) && (input & PI_UP) && !(input & PI_DOWN)) {
			if (!field_4) {
				move[1] = 1.0f;
				p->sub_77610(10);
			}
		} else if (!(input & PI_LOOK) && !(input & PI_UP) && (input & PI_DOWN)) {
			move[1] = -1.0f;
			p->sub_77610(11);
		}
	}
	move *= p->sub_775b0(0) * 0.5f;
	move *= V_MIN(0.1f, dt);
	if (move.length_squared() > 0.0001)
		p->move_along_ground(move);
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->field_df0->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (fire && !p->field_df4 && (p->field_df0 && p->field_df0->get_classname() == classname_actor_weap_pcannon || move.length_squared() < 0.0001))
			p->field_df0->command |= WPF_FIRE;
	}
	if ((input & PI_JUMP) && !(old_input & PI_JUMP))
		sub_88210(p);
	if (p->field_bcc) {
		if ((input & PI_LEFT || input & PI_RIGHT) && p->field_bcc->type) {
			move = sub_87fd0(p, false, &range[0]);
			move.normalize();
			vec3_t forward(0.0f, 0.0f, 1.0f);
			vec3_t &facing = range[0];
			p->mass.axial.matrix.mult_vector(&facing, forward);
			move = facing + move;
			if (move.length_squared() < 0.1f) {
				p->sub_775d0(3);
				p->field_d8d = true;
			}
		}
	}
}

// On a ladder whose type is not 0 the direction is the opposite of the one the player faces.
void player_state_6_t::get_fire_dir(actor_player_e *p, vec3_t *dir)
{
	if (p->field_bcc && p->field_bcc->type) {
		ypr_2_cartes(dir, p->mass.c_rotation);
		dir->negate();
	} else {
		player_state_t::get_fire_dir(p, dir);
	}
}

void player_state_6_t::get_fire_origin(actor_player_e *p, vec3_t *pos)
{
	if (p->field_bcc && p->field_bcc->type) {
		pos->set(0.0f, (p->mass.dimensions[1] * 0.5f), -p->mass.dimensions[2]);
		p->mass.axial.matrix.mult_point(pos);
		return;
	}
	player_state_t::get_fire_origin(p, pos);
}
