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
			vec3_t dir, back;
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

static inline float flat_length(const vec2_t &v)
{
	return (float)sqrt(v[0] * v[0] + v[1] * v[1]);
}

static inline vec2_t flat(const float x, const float z)
{
	vec2_t v(x, z);
	return v;
}

void player_state_3_t::vf_16(actor_player_e *p)
{
	vec3_t move(0.0f, 0.0f, 0.0f), view, gravity;
	float scale = 1.0f;
	int anim = 1;
	bool busy = p->field_c1c == 10 || p->field_c1c == 15 || p->field_c1c == 16;
	float dt = p->server->loc_tdelta;
	float now = p->server->loc_time;
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	if (input == 0 && !(fabs(p->field_1108) > 0.001f))
		field_4 += dt;
	else
		field_4 = 0.0f;
	if (p->field_c10 != 2 && ((input & PI_LEFT) && !(old_input & PI_LEFT) || (input & PI_RIGHT) && !(old_input & PI_RIGHT)))
		p->field_e24 = now;
	if (!busy) {
		move = sub_87fd0(p, false, &view);
		if (!(old_input & PI_KICK) && (input & PI_KICK) && p->field_c10 != 4) {
			if (p->field_c10 == 3 && p->field_e40.length_squared() > 100.0f)
				p->sub_775d0(15);
			else
				p->sub_775d0(14);
		}
	}
	vf_20(p);
	p->field_e34.set(0.0f, 0.0f, 0.0f);
	if (!busy && move.length_squared() > 0.0001 && p->field_b20 && (!(input & PI_DOWN) || p->sub_775b0(22) > 0.0f)) {
		if (sub_89390(p)) {
			if (p->on_ground && !(now - p->field_e24 >= 0.11f))
				anim = 2;
			else if (p->field_10fa && p->on_ground) {
				p->field_e40.set(0.0f, 0.0f, 0.0f);
				p->field_e24 = now;
			} else {
				p->field_e34 = move * p->sub_775b0(0);
				anim = 3;
			}
		}
	}
	if ((p->field_c10 == 2 || anim == 2) && anim != 3) {
		anim = 2;
		move = sub_87fd0(p, true, &view);
		p->field_e34 = move * p->sub_775b0(0);
	}
	if (move.length_squared() > 0.001 && p->field_c10 != 2) {
		p->mass.c_rotation = move;
		p->mass.c_rotation.normalize();
		cartes_2_ypr(&p->mass.c_rotation, p->mass.c_rotation);
	}
	if ((input & PI_DOWN) && !(input & PI_UP)) {
		if (p->sub_775b0(22) > 0.0f) {
			p->set_delta(vec3_t(0.0f, dt * -300.0f, 0.0f));
		}
		if (p->on_ground)
			scale = 0.5f;
	}
	p->set_height_scale(scale);
	if (!busy && p->get_height_scale() < 1.0f) {
		p->field_e34.set(0.0f, 0.0f, 0.0f);
		anim = 4;
		p->sub_77800(false);
	}
	if ((input & PI_UP) && !(input & PI_DOWN)) {
		if (p->sub_775b0(22) > 0.0f) {
			p->set_delta(vec3_t(0.0f, dt * 300.0f, 0.0f));
		}
		if (!busy)
			p->sub_77620(2);
	}
	if (p->field_df0) {
		p->field_df0->command &= ~WPF_FIRE;
		bool fire = (input & PI_FIRE) != 0;
		if (p->field_df0->weapon == 1)
			fire |= (input & PI_FIRE2) != 0;
		if (!busy && !p->field_df4 && fire && !p->sub_7e030(p->field_c1c))
			p->field_df0->command |= WPF_FIRE;
	}
	if (!busy && (input & PI_JUMP) && !(old_input & PI_JUMP)) {
		if (p->on_ground) {
			if (sub_88210(p))
				anim = 5;
		} else {
			if ((float)p->server->loc_time - p->field_e10 > 0.2f && p->field_e14 < p->field_e10 && p->field_e6c[1] - 50.0f <= p->mass.r_position[1]) {
				if (flat_length(flat(p->vf_100()[0], p->vf_100()[2])) >= p->sub_775b0(0) * 0.75f)
					anim = 8;
				p->apply_acceleration(vec3_t(0.0f, -p->mass.position_velocity[1], 0.0f));
				if (!(fabs(p->mass.position_velocity[1]) <= p->sub_775b0(5)) && (!(p->field_e60[1] > 0.0f) || !(p->mass.position_velocity[1] < 0.0f))) {
					p->apply_acceleration(vec3_t(0.0f, p->sub_775b0(2), 0.0f));
				} else {
					game_module->sub_e7e00(p, &gravity);
					gravity /= p->mass.weight;
					float height = p->sub_775b0(2) * p->sub_775b0(2) / (gravity[1] * 2.0f);
					height = fabs(p->sub_775b0(1) * p->sub_775b0(1) / (gravity[1] * 2.0f) + height) - (p->mass.r_position[1] - p->field_e6c[1]);
					p->apply_acceleration(vec3_t(0.0f, sqrt(fabs(height * gravity[1] * 2.0f)), 0.0f));
				}
				p->sub_77e60(1, 0);
			}
			p->field_e14 = p->server->loc_time;
		}
	}
	if (sub_89160(p->model_inst, p->field_c60) > 0.0f) {
		if (p->field_c1c == 10)
			p->sub_77620(10);
		if (p->field_c1c == 15)
			p->sub_77620(15);
		if (p->field_c1c == 16)
			p->sub_77620(16);
	}
	if (p->field_e58 > 0) {
		if (p->field_e58 == 2)
			p->sub_77620(16);
		else
			p->sub_77620(15);
		p->field_e58 = 0;
	}
	p->sub_77610(anim);
}

void player_state_3_t::vf_19(actor_player_e *p)
{
	bool keep = false;
	vec3_t end;
	if ((p->field_c10 == 5 || p->field_c10 == 8) && sub_89160(p->model_inst, p->field_d24) > 0.0f) {
		keep = true;
		p->sub_77610(p->field_c10);
	}
	if (p->field_c0c == 5 || p->field_c0c == 8)
		keep = true;
	if (p->field_c10 >= 5 && p->field_c10 <= 7) {
		vec2_t side(p->vf_100()[0], p->vf_100()[2]);
		float speed = (float)sqrt(side[0] * side[0] + side[1] * side[1]);
		speed = speed / p->sub_775b0(0);
		speed = V_MAX(0.0f, V_MIN(1.0f, speed));
		for (int i = 0; p->field_d24[i]; i++) {
			float age = (float)skmod_get_time() - (float)skmod_get_anim_parm(p->model_inst, p->field_d24[i], 0);
			float t = V_MAX(0.0f, V_MIN(1.0f, age * 3.3333333f));
			if (*p->field_d54[i] == 'm') {
				float weight = t * speed;
				if (skmod_get_anim_parm(p->model_inst, p->field_d24[i], 4) != weight)
					skmod_set_anim_parm(p->model_inst, p->field_d24[i], 4, weight);
			} else if (*p->field_d54[i] == 'i') {
				float weight = (1.0f - speed) * t;
				if (skmod_get_anim_parm(p->model_inst, p->field_d24[i], 4) != weight)
					skmod_set_anim_parm(p->model_inst, p->field_d24[i], 4, weight);
			}
		}
	}
	if (!keep && !p->on_ground) {
		vec3_t to = p->mass.r_position - vec3_t(0.0f, 10.0f, 0.0f);
		if (!phys_bound_collide(p->server, p->mass.r_position, to, p->mass.dimensions, &end, &p->mass.stop_matcher, &p->mass.stop_matcher)) {
			p->sub_77610(6);
			if (p->sub_775b0(1) * -0.5f > p->mass.position_velocity[1]) {
				p->sub_77610(7);
				if (p->field_c10 != 7)
					p->field_e84 = p->get_world_pos();
			}
		}
	}
}

// Sends the server what the player asks for: switches, teleports, ladders, tracks, bars, items and edges.

// Whether the player can use this object: a hint is shown.

static inline void net_send_vector(entity_t *e, const vec3_t &v, bool reliable)
{
	e->net_send(&v, sizeof(v), reliable);
}

void player_state_3_t::vf_18(actor_player_e *p)
{
	bool found = false;
	unsigned int input = p->field_e00;
	unsigned int old_input = p->field_e04;
	object_e *edge = 0;
	bool level = false;
	bool loop = false;
	float now = p->server->loc_time;
	vec3_t point, delta;
	spawn_search("s=%d?g=%d", p->sid, 0xe1);
	entity_t *e = spawn_search_get();
	while (e && !found) {
		if (sub_86970(p, e))
			p->sub_78170(e);
		if ((e->type & 0x20) && ((class_1379c8 *)e)->area_active.value && ((class_1379c8 *)e)->vf_110(p)) {
			if ((e->type_user & 0x20) && ((area_switch_e *)e)->vf_115()) {
				if (!(input & PI_LOOK) && (input & PI_UP) && !(old_input & PI_UP)) {
					if (p->server->flags & 8) {
						p->net_send_u8(7, true);
						p->net_send_u32(e->uid, true);
					}
					found = true;
				}
			} else if ((e->type_user & 0x80) && !((area_teleport_e *)e)->effect_type) {
				if (p->on_ground && !(input & PI_LOOK) && (input & PI_UP) && !(old_input & PI_UP)) {
					p->sub_7f2f0((area_teleport_e *)e);
					found = true;
				}
			} else if (e->type_user & 0x40) {
				if (((area_ladder_e *)e)->sub_9a460(p, &level)) {
					vec3_t target;
					target = ((area_ladder_e *)e)->get_world_pos();
					target[1] = 0.0f;
					if (!level && p->field_b20)
						p->field_b20->vf_123(&target);
					vec3_t rotation;
					rotation = p->mass.c_rotation;
					vec3_t origin(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
					delta = target - origin;
					if (delta.length_squared() > 0.001) {
						delta.normalize();
						cartes_2_ypr(&rotation, delta);
					}
					if (p->server->flags & 8) {
						p->net_send_u8(10, true);
						net_send_vector(p, target, true);
						net_send_vector(p, rotation, true);
						net_send_vector(p, p->mass.c_rotation, true);
						p->net_send_u32(e->uid, true);
					}
					found = true;
				}
			} else if (e->type_user & 1) {
				game_track_e *track = (game_track_e *)e;
				if (track->vf_112() == 2) {
					float y, height;
					if (track->vf_122(p, &y, &height, &loop) || loop) {
						vec3_t pos, target, rotation;
						bool start = false;
						int segment, step;
						pos = p->mass.r_position;
						if (y <= height) {
							segment = 0;
							step = 0;
							target = track->route_point[track->route_point_count - 1];
						} else {
							segment = track->route_point_count - 2;
							step = track->step_count[segment] - 1;
							target = track->route_point[0];
						}
						pos[1] = 0.0f;
						track->vf_123(&pos);
						vec3_t origin(p->mass.r_position[0], 0.0f, p->mass.r_position[2]);
						delta = pos - origin;
						if (delta.length_squared() < 0.001)
							delta = target - origin;
						delta.normalize();
						cartes_2_ypr(&rotation, delta);
						if (!loop)
							start = true;
						if (p->server->flags & 8) {
							p->net_send_u8(9, true);
							net_send_vector(p, pos, true);
							net_send_vector(p, target, true);
							net_send_vector(p, rotation, true);
							net_send_vector(p, p->mass.c_rotation, true);
							p->net_send(&segment, sizeof(segment), true);
							p->net_send(&step, sizeof(step), true);
							p->net_send(&start, sizeof(start), true);
							p->net_send_u32(e->uid, true);
						}
						found = true;
					}
				}
			}
		} else if (e->type & 0x200000) {
			monkey_bar_e *bar = (monkey_bar_e *)e;
			if ((e->type_user & 1) && now - bar->field_a48 > 0.35f && sub_89510(p, bar, &point)) {
				vec3_t delta = point - bar->get_world_pos();
				if (p->server->flags & 8) {
					p->net_send_u8(8, true);
					net_send_vector(p, delta, true);
					p->net_send_u32(e->uid, true);
				}
				found = true;
			}
		} else if ((e->type & 2) && (e->type_user & 0x10000) && p->on_ground) {
			activated_item_e *item = (activated_item_e *)e;
			if (item->mass.r_position.dist_squared(p->mass.r_position) < 3600.0f && (!item->activate_once || !item->field_d5c)) {
				if (!(input & PI_LOOK) && (input & PI_UP) && !(input & PI_DOWN)) {
					if (p->server->flags & 8) {
						p->net_send_u8(6, true);
						p->net_send_u32(e->uid, true);
					}
					found = true;
				}
			}
		}
		e = spawn_search_get();
	}
	spawn_search_stop();
	if (p->field_b7c != 8 && sub_89a40(p, &point, &edge)) {
		vec3_t delta = point - edge->get_world_pos();
		if (p->server->flags & 8) {
			p->net_send_u8(5, true);
			net_send_vector(p, delta, true);
			net_send_vector(p, p->mass.c_rotation, true);
			p->net_send_u32(edge->uid, true);
		}
	}
}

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

void player_state_3_t::vf_20(actor_player_e *p)
{
	if (field_4 > 0.0f && field_8 > -1) {
		if (sub_89160(p->model_inst, p->field_c60) == 0.0f) {
			if (--field_8 >= 0) {
				p->field_d8c = true;
				p->sub_77620(13);
				switch (talks[field_c][field_8]) {
				case 0:
					p->sub_77fb0("talkintomeA", 1.0f, false, false);
					break;
				case 1:
					p->sub_77fb0("talkintomeB", 1.0f, false, false);
					break;
				case 2:
					p->sub_77fb0("talkintomeC", 1.0f, false, false);
					break;
				}
			} else {
				field_4 = 0.0f;
			}
		}
	} else if (field_4 > 45.0f) {
		if (p->field_c1c >= 12 && p->field_c1c <= 14 && sub_89160(p->model_inst, p->field_c60) == 0.0f) {
			field_4 = 0.0f;
		} else if (p->field_c1c < 12 || p->field_c1c > 14) {
			int i = rand() % 3 + 12;
			p->sub_77620(i);
			if (i - 12 == 1 && p->field_df0 && p->field_df0->weapon == 0) {
				field_8 = 2;
				field_c = rand() % 6;
				switch (talks[field_c][field_8]) {
				case 0:
					p->sub_77fb0("talkintomeA", 1.0f, false, false);
					break;
				case 1:
					p->sub_77fb0("talkintomeB", 1.0f, false, false);
					break;
				case 2:
					p->sub_77fb0("talkintomeC", 1.0f, false, false);
					break;
				}
			}
		}
	} else {
		p->sub_77620(1);
		field_8 = -1;
	}
}

void player_state_3_t::touch(actor_player_e *p, colldesc_t *desc)
{
	bool monster = false;
	bool kick = false;
	if ((desc->entity->type & 2) && (desc->entity->type_user & 0x20) && p->mass.stop_matcher.validate(desc->entity) && ((class_12b838 *)desc->entity)->vf_145())
		monster = true;
	if (p->field_c1c == 4)
		kick = true;
	if (monster) {
		p->field_e34.reset();
		p->field_e40.reset();
		vec3_t dir, back;
		dir = p->get_world_pos() - ((object_e *)desc->entity)->get_world_pos();
		if (p->get_world_pos()[1] - p->mass.dimensions[1] - p->mass.dimensions_yred < ((object_e *)desc->entity)->get_world_pos()[1] + ((object_e *)desc->entity)->mass.dimensions[1] - ((object_e *)desc->entity)->mass.dimensions_yred) {
			float height = fabs(dir[1]);
			dir[1] = 0.0f;
			float length = sqrt(dir[0] * dir[0] + dir[2] * dir[2]);
			if (length < 0.001f) {
				ypr_2_cartes(&dir, p->mass.c_rotation);
				dir.negate();
			}
			dir.normalize();
			dir *= length + height;
		} else if (dir[1] > 0.0f) {
			dir[1] = 0.0f;
			dir.normalize();
			dir[1] = 1.0f;
			dir.normalize();
			vec3_t step;
			step = dir * 30.0f;
			vec3_t to = step + p->get_world_pos();
			if (phys_bound_test(p->server, p->get_world_pos(), to, p->mass.dimensions, &p->mass.coll_matcher, &p->mass.stop_matcher))
				dir.rotate_yaw(180.0f);
			if ((desc->entity->type & 2) && (desc->entity->type_user & 0x20)) {
				back[0] = -dir[0];
				back[1] = 0.0f;
				back[2] = -dir[2];
				((class_137000 *)desc->entity)->vf_102(1, 3.0f, back, p, p);
				((class_12b838 *)desc->entity)->sub_2f1b0(back, 350);
			}
		}
		if (dir[1] > 0.0f || (float)p->server->loc_time - p->field_e5c > 0.5 && p->field_e4c.length_squared() == 0.0f) {
			if (!kick)
				p->sub_7acb0(dir, 400);
		}
	}
}
