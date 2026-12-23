// State 4 of the player: walks onto another track. Class, file and member names are ours; every class is a file of its own, because the originals follow each other in another order than the numbers.
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/gen/game_track_e.h"

void player_state_4_t::enter(actor_player_e *p, int previous)
{
	p->field_b1c = false;
	p->sub_77800(true);
}

void player_state_4_t::leave(actor_player_e *p, int next)
{
}

void player_state_4_t::store(actor_player_e *p, void *file)
{
	int version = 1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &p->field_be0, sizeof(p->field_be0));
	vfs_write(file, &p->field_bec, sizeof(p->field_bec));
	vfs_write(file, &p->field_bf8, sizeof(p->field_bf8));
	vfs_write(file, &p->field_b58, sizeof(p->field_b58));
	vfs_write(file, &p->field_b1c, sizeof(p->field_b1c));
}

void player_state_4_t::restore(actor_player_e *p, void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &p->field_be0, sizeof(p->field_be0));
	vfs_read(file, &p->field_bec, sizeof(p->field_bec));
	vfs_read(file, &p->field_bf8, sizeof(p->field_bf8));
	vfs_read(file, &p->field_b58, sizeof(p->field_b58));
	vfs_read(file, &p->field_b1c, sizeof(p->field_b1c));
}

// Angles of a direction, in place.

static inline void direction_to_angles(vec3_t *v)
{
	vec3_normalize(v);
	cartes_2_ypr(v, *v);
}

void player_state_4_t::think(actor_player_e *p)
{
	double dt = p->server->loc_tdelta;
	vec3_t pos, step, rotation, old[2];
	pos.set(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
	vf_16(p);
	vf_17(p);
	p->set_height_scale(1.0f);
	p->field_1118->sub_8a510(false, false);
	if (p->field_b20 && p->field_b20->vf_112() == 2) {
		game_track_e *track = (game_track_e *)p->field_b20;
		step = p->mass.c_rotation;
		ypr_2_cartes(&step, step);
		step *= p->sub_775b0(0);
		float t = dt;
		step *= V_MIN(0.1f, t);
		if (!p->field_b1c) {
			p->mass.c_rotation = p->field_be0 - pos;
			direction_to_angles(&p->mass.c_rotation);
			if ((pos - (pos + step)).length_squared() >= (pos - p->field_be0).length_squared()) {
				p->field_b1c = true;
				old[0] = p->mass.r_position;
				track->vf_116(p);
				track->vf_114(p, &rotation);
				p->mass.r_position = old[0];
				vec3_t &first = track->route_point[0], &last = track->route_point[track->route_point_count - 1];
				if (last.dist_squared(p->field_be0) < first.dist_squared(p->field_be0))
					rotation[1] += 180.0f;
				ypr_2_cartes(&p->mass.c_rotation, rotation);
				step = p->mass.c_rotation * p->sub_775b0(0);
				step *= V_MIN(0.1f, t);
				cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
			}
			p->move_along_ground(step);
			p->sub_77610(3);
		} else {
			p->field_b20->vf_113(p, &step);
			p->field_b20->vf_120(p, step);
			if ((pos - (pos + step)).length_squared() > (pos - p->field_bec).length_squared()) {
				step = p->field_bec - pos;
				p->move_along_ground(step);
				p->field_b20 = 0;
			} else {
				p->move_along_ground(step);
				p->sub_77610(3);
			}
		}
	}
	if (!p->field_b20) {
		p->mass.c_rotation = p->field_bf8;
		p->sub_775d0(3);
		p->sub_77610(1);
	}
}

void player_state_4_t::physics(actor_player_e *p)
{
	p->apply_gravity();
}

void player_state_4_t::vf_16(actor_player_e *p)
{
	if (p->field_df0)
		p->field_df0->command &= ~WPF_FIRE;
	p->sub_77610(3);
	p->sub_77620(1);
}

void player_state_4_t::touch(actor_player_e *p, colldesc_t *desc)
{
	if (desc->field_34 && (desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity))
		((class_137000 *)desc->entity)->vf_102(0, 100000.0f, p->vf_100(), p, p);
}
