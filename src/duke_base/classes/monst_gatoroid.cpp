// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_1284e8.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_module_t.h"
#include "game/gen/monst_gatoroid1_e.h"
#include "game/gen/monst_gatoroid2_e.h"
#include "game/gen/monst_gatoroid3_e.h"
#include "game/gen/monst_gatoroidB_e.h"
#include "p3/p3_system.h"

const char *classname_monst_gatoroid1 = "monst_gatoroid1";
const char *classname_monst_gatoroid2 = "monst_gatoroid2";
const char *classname_monst_gatoroid3 = "monst_gatoroid3";
const char *classname_monst_gatoroidB = "monst_gatoroidB";

monst_anim_set_t class_1284e8::anims;

class_1284e8::class_1284e8()
{
	monst_type = 7;
	field_bdc = 0;
	flash_shader = 0;
	flash = false;
	fire_sound = 0;
	moves.combo = false;
	combo_time = 0.0f;
	combo_step = 0;
	moves.near_player = false;
	flags.can_morph = true;
	casings = 0;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	casing_dist = 0.0f;
	flags.gun_light = true;
}

class_1284e8::~class_1284e8()
{
}

void class_1284e8::init()
{
	class_12b838::init();
	left_shot_time = 0.0f;
	kick_time = 0.0f;
	next_kick_time = 0.0f;
	moves.kick = false;
	moves.jump_kick = false;
	moves.left_shot = false;
	moves.jump = false;
	moves.back_off = false;
	flags.punch_flash = true;
	fire_sound = snd_new("sounds/e02/monst/gatoroid_fire.ogg", 1, server);
	if (fire_sound)
		snd_distances(fire_sound, 1000.0f, 3000.0f);
	kick_prep_sound = snd_new("sounds/e02/monst/gatoroid_kick_prep.ogg", 1, server);
	if (kick_prep_sound)
		snd_distances(fire_sound, 1000.0f, 3000.0f);
	kick_sound = snd_new("sounds/e02/monst/gatoroid_kick.ogg", 1, server);
	if (kick_sound)
		snd_distances(fire_sound, 1000.0f, 3000.0f);
	sounds.voice[MSND_PAIN].set("sounds/e02/monst/gatoroid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_IDLE].set("sounds/e02/monst/gatoroid_idle.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_DEATH].set("sounds/e02/monst/gatoroid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e02/monst/gatoroid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;

	if (model_inst && attachment_count > 0) {
		skmod_set_part_visible_by_name(attachments[0], "hat", false);
		skmod_set_part_visible_by_name(attachments[0], "cuffs", false);
		skmod_set_part_visible_by_name(attachments[0], "loincloth", false);
		skmod_set_part_visible_by_name(attachments[0], "sword", false);
		skmod_set_part_visible_by_name(attachments[0], "armor", false);
		if (get_classname() != classname_monst_gatoroid1) {
			skmod_set_part_visible_by_name(attachments[0], "hat", true);
			if (get_classname() == classname_monst_gatoroid3 || get_classname() == classname_monst_gatoroidB) {
				skmod_set_part_visible_by_name(attachments[0], "sword", true);
				skmod_set_part_visible_by_name(attachments[0], "armor", true);
			}
		}
	}

	// muzzle flash: a quad of two triangles
	flash_shader = mm_precache("shaders/effects/pigcop_weapon_flash.shd");
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
	flash_colors[0] = 0xffffffff;
	flash_colors[1] = 0xffffffff;
	flash_colors[2] = 0xffffffff;
	flash_colors[3] = 0xffffffff;
	flash_colors[4] = 0xffffffff;
	flash_colors[5] = 0xffffffff;
	flash_vertices[0].set(0.0f, 7.0f, -7.0f);
	flash_vertices[1].set(0.0f, 7.0f, 7.0f);
	flash_vertices[2].set(0.0f, -7.0f, -7.0f);
	flash_vertices[3].set(0.0f, 7.0f, 7.0f);
	flash_vertices[4].set(0.0f, -7.0f, 7.0f);
	flash_vertices[5].set(0.0f, -7.0f, -7.0f);

	muzzle_right.set(10.0f, 13.48f, 40.0f);
	muzzle_right *= scale;
	muzzle_left.set(-13.0f, 13.48f, 18.0f);
	muzzle_left *= scale;
	moves.two_guns = true;
	shot_count = 0;
	casings = 0;
}

void class_1284e8::destroy()
{
	if (fire_sound) {
		snd_delete(fire_sound);
		fire_sound = 0;
	}
	if (kick_prep_sound) {
		snd_delete(kick_prep_sound);
		kick_prep_sound = 0;
	}
	if (kick_sound) {
		snd_delete(kick_sound);
		kick_sound = 0;
	}
	if (flash_shader) {
		ci_dec_refs(flash_shader);
	}
	flash_shader = 0;
	class_12b838::destroy();
}

void class_1284e8::c_handler()
{
	if (field_a14 | flags.dormant) {
		class_137378::c_handler();
		return;
	}
	float now = server->loc_time;
	if (flags.idle_pending && now > idle_time) {
		if (!moves.two_guns) {
			flags.idle_pending = false;
			flash_position = muzzle_right;
		} else {
			shot_count++;
			idle_time += 0.1f;
			moves.left_shot = true;
			if (shot_count & 1) {
				flash_position = muzzle_right;
				casing_offset = casing_right;
			} else {
				flash_position = muzzle_left;
				casing_offset = casing_left;
			}
			if (shot_count > 10) {
				shot_count = 0;
				flags.idle_pending = false;
			}
		}
		flash = true;
		flash_alpha = 1.0f;
		flash_rate = 5.0f;
		vf_186();
	} else if (moves.combo && now > combo_time) {
		if (combo_step == 8) {
			moves.combo = false;
			moves.back_off = true;
			combo_step = 0;
		}
		if (combo_step == 7) {
			combo_step = 8;
			combo_time = now + 0.27f;
		}
		if (combo_step == 6) {
			combo_step = 7;
			combo_time = now + 0.33f;
		}
		if (combo_step == 5) {
			combo_step = 6;
			combo_time = now + 0.23f;
		}
		if (combo_step == 4) {
			combo_step = 5;
			combo_time = now + 0.13f;
		}
		if (combo_step == 3) {
			combo_step = 4;
			combo_time = now + 0.47f;
		} else if (combo_step == 2) {
			combo_step = 3;
			combo_time = now + 0.3f;
		} else if (combo_step == 1) {
			combo_step = 2;
			combo_time = now + 0.13f;
		}
		flags.punch_flash = true;
		punch_flash_time = server->loc_time;
		punch_flash_pos.set(0.0f, (rand() & 7) + 10.0f, (rand() & 7) + 50.0f);
		vf_187();
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (moves.left_shot && get_time() > left_shot_time) {
		flash_position = muzzle_left;
		flash = true;
		flash_alpha = 1.0f;
		flash_rate = 5.0f;
		vf_186();
	} else if (moves.kick && get_time() > kick_time) {
		moves.kick = false;
		sub_1c7c0();
	}
	if (flash == true)
		sub_1e560();
}

void class_1284e8::vf_149()
{
	if (flags.dead)
		return;
	if (!moves.can_leap && leap_time <= server->loc_time)
		moves.can_leap = true;
	if ((anim >= 42 && anim <= 44) || get_height_scale() != 1.0f) {
		tmatcher_t matcher;
		matcher.reset_rules(false);
		matcher.accept_superset(0x100, 0, true);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		if (mass.position_velocity[1] <= 0.0f) {
			on_ground = true;
			set_height_scale(1.0f);
			if (get_height_scale() != 1.0f) {
				vec3_t to = mass.r_position - vec3_t(0.0f, mass.dimensions[1], 0.0f);
				colldesc_t *desc = phys_ray_test(server, mass.r_position, to, &matcher, &matcher);
				if (desc) {
					mass.r_position[1] = desc->local_pos[1] + mass.dimensions[1];
					set_transforms_dirty();
				}
				set_height_scale(1.0f);
			}
		}
	}
	if (moves.back_off && on_ground) {
		if ((anim < 24 || anim > 40) && anim != 17 && anim != 18 && anim < 42) {
			sub_1d460();
			moves.back_off = false;
			return;
		}
	}
	if (moves.jump_kick)
		vf_152();
	else
		class_12b838::vf_149();
	if (!flags.alert && anim != 17 && anim != 18 && anim < 42 && anim != 13 && anim != 14 && state != 12 && state != 13 && on_ground
		&& state != 7 && state != 8) {
		if (sub_1cde0())
			sub_1cfe0();
		else if (sub_1d100())
			sub_1d1e0();
	}
	if (flags.alert && vf_158(player->mass.r_position))
		moves.near_player = true;
}

void class_1284e8::vf_152()
{
	if (!flags.sees_player) {
		vf_151();
		return;
	}
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	vec3_t target = player->mass.r_position;
	vec3_t here = mass.r_position;
	float dist = (target[0] - here[0]) * (target[0] - here[0]) + (target[2] - here[2]) * (target[2] - here[2]);
	float reach;
	if (melee_dist > 0.0f)
		reach = (ranged_dist + melee_dist) * 0.3f;
	else
		reach = melee_dist;
	bool can_kick = false;
	if (moves.two_guns && !moves.jump_kick && dist <= reach * reach && player->on_ground && player->field_b7c == 3 && player->field_c10 != 4
		&& now > next_kick_time)
		can_kick = true;
	if (dist < ranged_dist * ranged_dist && (dist > reach * reach || !can_kick)) {
		if ((anim < 24 || anim > 40) && (anim < 42 || anim > 44) && now > next_attack_time) {
			if (!moves.jump_kick && sub_1c9d0()) {
				state = 14;
				if (sub_1cb40())
					moves.jump = true;
			} else if (moves.jump_kick && now > next_attack_time) {
				sub_1d580();
				moves.jump_kick = false;
			}
		} else if ((anim < 24 || anim > 40) && sub_1cca0() && moves.jump) {
			sub_1cd20();
			moves.jump = false;
		} else {
			state = 3;
		}
	} else if (dist <= melee_dist * melee_dist) {
		if (anim < 24 || anim > 40)
			state = 15;
	} else {
		if (vf_181(&destination))
			vf_182(mass.r_position + direction * 50.0f);
		if (sub_1d2e0() && !can_kick)
			sub_1d460();
		else
			state = 6;
	}
}

void class_1284e8::vf_153()
{
	moves.jump_kick = false;
	if (anim != 13 && anim != 14 && state != 12 && state != 13 && flags.turn_clear) {
		if (vf_181(0) || anim < 15 || anim > 16)
			flags.want_turn = true;
	} else {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		vf_182(mass.r_position + direction * 50.0f);
		state = 6;
	}
	flags.sees_player = false;
	moves.near_player = false;
	vf_166();
}

void class_1284e8::vf_151()
{
	vec3_t direction;
	moves.jump_kick = false;
	float now = server->loc_time;
	if (vf_156()) {
		if (vf_158(player->mass.r_position)) {
			if (sub_1cde0()) {
				sub_1cfe0();
				return;
			}
			if (!flags.blocked) {
				if (next_state_time < now) {
					bool walking = anim >= 15 && anim <= 16;
					if (!walking) {
						if (vf_181(&destination)) {
							ypr_2_cartes(&direction, mass.c_rotation);
							vf_182(mass.r_position + direction * 233.0f);
						}
						state = 6;
					} else {
						vf_182(mass.r_position);
						state = 3;
					}
					next_state_time = ((rand() & 2) + state_change_time) * 0.5f + now;
				}
			} else {
				vf_182(mass.r_position);
				state = 3;
				next_state_time = ((rand() & 2) + state_change_time) * 0.5f + now;
			}
		} else {
			if (sub_1cde0()) {
				sub_1cfe0();
				return;
			}
			if (!flags.blocked) {
				if (vf_181(&destination)) {
					if (anim != 13 && anim != 14 && state != 12 && state != 13 && flags.turn_clear) {
						flags.want_turn = true;
						vf_182(mass.r_position);
					} else {
						ypr_2_cartes(&direction, mass.c_rotation);
						vf_182(mass.r_position + direction * 25.0f);
						state = 6;
					}
				} else if (anim < 15 || anim > 16) {
					state = 6;
				}
			} else {
				vf_182(mass.r_position);
				state = 3;
				if (next_state_time < now && anim != 13 && anim != 14 && flags.turn_clear)
					flags.want_turn = true;
			}
		}
	} else if (vf_157()) {
		if (sub_1d100()) {
			sub_1d1e0();
			return;
		}
		if (vf_158(player->mass.r_position)) {
			if (vf_181(&destination)) {
				ypr_2_cartes(&direction, mass.c_rotation);
				vf_182(mass.r_position + direction * 133.0f);
			}
			if (anim < 15 || anim > 16)
				state = 6;
		} else {
			if (vf_181(&destination))
				flags.want_turn = true;
			else if (anim < 15 || anim > 16)
				state = 6;
		}
	} else {
		class_12b838::vf_151();
	}
}

void class_1284e8::vf_215()
{
	if (!player)
		return;
	float y = mass.r_position[1];
	vec3_t goal;
	ypr_2_cartes(&goal, player->mass.c_rotation);
	goal *= player->mass.dimensions[0] + mass.dimensions[0];
	goal += player->get_world_pos();
	goal[1] = y;
	field_b20->vf_123(&goal);
	set_delta(goal - get_world_pos());
	actor_player_e *target = player;
	target->sub_77620(11);
	if (target->field_b7c == 3)
		target->sub_775d0(2);
}

void class_1284e8::sub_1c7c0()
{
	if (player) {
		player->sub_7acb0(player->get_world_pos() - get_world_pos(), 400);
		player->field_e58 = 0;
	}
}

bool class_1284e8::vf_164()
{
	bool result = false;
	vec3_t from, to;
	ypr_2_cartes(&to, mass.c_rotation);
	to *= 50.0f;
	to += mass.r_position;
	from = to;
	to[1] -= mass.dimensions[1] * 100.0f;
	if (!phys_bound_test(server, from, to, vec3_t(1.0f, 1.0f, 1.0f), &mass.stop_matcher, &mass.stop_matcher))
		result = true;
	return result;
}

void class_1284e8::vf_165()
{
	if (anim != 13 && anim != 14 && state != 12 && state != 13 && (anim < 24 || anim > 40) && state != 14 && anim != 17 && anim != 18 && anim < 42
		&& state != 8 && state != 7) {
		flags.blocked = vf_164();
		if (flags.blocked) {
			if (!sub_1d2e0())
				if (flags.alert)
					state = 3;
				else
					state = 1;
			else
				sub_1d460();
		}
	}
}

void class_1284e8::vf_166()
{
	class_12b838::vf_166();
}

// True if the gun is level with the player but something is in the way.
bool class_1284e8::sub_1c9d0()
{
	float y = get_world_pos()[1] + muzzle_right[1];
	float bottom = player->get_world_pos()[1] - player->mass.dimensions_yred;
	if (!(player->mass.dimensions[1] - player->mass.dimensions_yred + bottom < y || bottom - player->mass.dimensions[1] > y))
		return true;
	vec3_t from = get_world_pos();
	vec3_t to = player->get_world_pos();
	colldesc_t *desc = phys_ray_test(server, from, to, &mass.stop_matcher, &mass.stop_matcher);
	if (desc && desc->entity != player)
		return true;
	if (flags.boss && flags.bit_15 && (rand() & 1)) {
		sub_1cfe0();
		return false;
	}
	float now = server->loc_time;
	next_attack_time = now + 0.55f;
	moves.jump_kick = true;
	next_anim = 41;
	snd_position(kick_prep_sound, mass.r_position);
	snd_play(kick_prep_sound);
	return false;
}

bool class_1284e8::sub_1cb40()
{
	if (player) {
		float bottom = player->get_world_pos()[1] - player->mass.dimensions_yred;
		if (!(player->mass.dimensions[1] - player->mass.dimensions_yred + bottom < get_world_pos()[1] - mass.dimensions[1])
			&& !(bottom - player->mass.dimensions[1] > get_world_pos()[1] + mass.dimensions[1])) {
			vec3_t target_dir, view;
			ypr_2_cartes(&target_dir, player->mass.c_rotation);
			ypr_2_cartes(&view, mass.c_rotation);
			const vec3_t &look = target_dir;	// without this second name the operands of the product change places
			float dot = look ^ view;
			if (dot < -0.75f)
				return true;
			if (dot < 0.0f && (rand() & 2))
				return true;
		}
	}
	return false;
}

void class_1284e8::vf_192(bool gib, bool in_front, int chance, int type)
{
	class_12b838::vf_192(gib, in_front, chance, type);
	if (fire_sound) {
		if (snd_playing(fire_sound)) {
			snd_stop(fire_sound);
		}
	}
}

bool class_1284e8::sub_1cca0()
{
	if (!on_ground)
		return false;
	vec3_t from, to;
	from = mass.r_position;
	to = from + vec3_t(0.0f, 180.0f, 0.0f);
	return phys_ray_test(server, from, to, &mass.stop_matcher, &mass.stop_matcher) ? false : true;
}

void class_1284e8::sub_1cd20()
{
	state = 8;
	next_anim = 17;
	if (!vf_181(&destination))
		next_state_time = server->loc_time;
	if (moves.can_leap) {
		apply_acceleration(vec3_t(0.0f, 1.0f, 0.0f) * 600.0f);
		moves.can_leap = false;
		leap_time = (float)server->loc_time + 0.5f;
	}
}

// True if there is an obstacle ahead with a floor on top that can be reached by a jump.
bool class_1284e8::sub_1cde0()
{
	if (on_ground) {
		vec3_t direction, from, to;
		ypr_2_cartes(&direction, mass.c_rotation);
		from = mass.r_position;
		to = from + vec3_t(0.0f, 1.0f, 0.0f) * 220.0f;
		to += direction * 20.0f;
		if (phys_bound_test(server, from, to, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher))
			return false;
		from = to;
		to = from + direction * 40.0f;
		if (phys_bound_test(server, from, to, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher))
			return false;
		from = to;
		to = from - vec3_t(0.0f, 150.0f, 0.0f);
		colldesc_t *desc = phys_bound_test(server, from, to, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher);
		if (desc && (desc->entity->type & 0x100))
			return true;
	}
	return false;
}

void class_1284e8::sub_1cfe0()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction = direction.rotate_delta(vec3_t(80.0f, 0.0f, 0.0f));
	state = 8;
	next_anim = 47;
	if (!vf_181(&destination))
		next_state_time = server->loc_time;
	if (moves.can_leap) {
		apply_acceleration(direction * 820.0f);
		moves.can_leap = false;
		leap_time = (float)server->loc_time + 0.5f;
	}
}

bool class_1284e8::sub_1d100()
{
	if (!on_ground)
		return false;
	vec3_t direction, from, to;
	ypr_2_cartes(&direction, mass.c_rotation);
	from = mass.r_position + direction * 50.0f;
	to = from - vec3_t(0.0f, mass.dimensions[1] * 5.0f, 0.0f);
	return phys_ray_test(server, from, to, &mass.stop_matcher, &mass.stop_matcher) ? false : true;
}

void class_1284e8::sub_1d1e0()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction = direction.rotate_delta(vec3_t(30.0f, 0.0f, 0.0f));
	state = 7;
	next_anim = 47;
	if (moves.can_leap) {
		apply_acceleration(direction * 350.0f);
		moves.can_leap = false;
		leap_time = (float)server->loc_time + 0.5f;
	}
}

// True if there is room and a floor behind.
bool class_1284e8::sub_1d2e0()
{
	bool result = true;
	if (!on_ground)
		return false;
	vec3_t direction, from, to;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction *= 100.0f;
	from = mass.r_position + vec3_t(0.0f, mass.dimensions[1] * 2.0f, 0.0f);
	to = from - direction;
	if (phys_bound_test(server, from, to, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher))
		return false;
	from = mass.r_position - vec3_t(0.0f, 100.0f, 0.0f) - direction;
	if (!phys_bound_test(server, from, to, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher))
		result = false;
	return result;
}

void class_1284e8::sub_1d460()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction = direction.rotate_delta(vec3_t(110.0f, 0.0f, 0.0f));
	state = 7;
	next_anim = 50;
	if (!vf_181(&destination))
		next_state_time = server->loc_time;
	if (moves.can_leap) {
		apply_acceleration(direction * 600.0f);
		moves.can_leap = false;
		leap_time = (float)server->loc_time + 0.5f;
	}
}

void class_1284e8::sub_1d580()
{
	if (on_ground && !flags.dead) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		direction = direction.rotate_delta(vec3_t(15.0f, 0.0f, 0.0f));
		flags.punch_flash = true;
		state = 8;
		next_anim = 42;
		if (!vf_181(&destination))
			next_state_time = server->loc_time;
		moves.jump_kicked = false;
		if (moves.can_leap) {
			apply_acceleration(direction * 850.0f);
			moves.can_leap = false;
			leap_time = (float)server->loc_time + 0.5f;
			set_height_scale(-0.75f);
		}
		snd_position(kick_sound, mass.r_position);
		snd_play(kick_sound);
	}
}

bool class_1284e8::vf_214()
{
	bool result = true;
	if (!on_ground)
		return result;
	if (destination.dist(mass.r_position) < 1.0f)
		return false;
	vec3_t from, to, size, hit;
	from = mass.r_position;
	ypr_2_cartes(&to, mass.c_rotation);
	to *= 50.0f;
	to += from;
	size = mass.dimensions;
	phys_bound_collide(server, from, to, size, &hit, &mass.stop_matcher, &mass.stop_matcher);
	vdatalist_t *list = phys_collide_history(server);
	int count = list->get_count();
	vdatalist_t::node_t *pos = 0;
	if (count > 0)
		pos = list->get_first();
	for (int i = 0; i < count && pos; i++) {
		if (vdatalist_t::get_data(pos)) {
			vf_182(mass.r_position);
			result = false;
		}
	}
	if (gravity_disabled)
		return result;
	if (!result)
		return false;
	from = to;
	float height = size[1] * 4.0f;
	to[1] -= height;
	size.set(1.0f, 1.0f, 1.0f);
	phys_bound_collide(server, from, to, size, &hit, &mass.stop_matcher, &mass.stop_matcher);
	phys_collide_history(server);
	return result;
}

void class_1284e8::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	class_12da78 *bullet = (class_12da78 *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_right[1];
		bullet->mass.position_velocity = direction * 200.0f;
		bullet->sub_39000(this, 0.2f, true, false);
		if (gun_light->state == 0) {
			gun_light->state = 1;
			gun_light->time = (float)get_time() + 0.05f;
			gun_light->position.set(0.0f, 0.0f, 50.0f);
			mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
			gun_light->position += bullet->mass.r_position;
		}
	}
	if (moves.two_guns && casings) {
		vec3_t fire_dir;
		vf_135(&fire_dir);
		casings->activate.send(sid, uid, 1);
		casings->mass.r_position = mass.r_position + casing_offset;
		casings->mass.r_position += fire_dir * casing_dist;
		vec3_t side(0.0f, 0.0f, 1.0f);
		direction = fire_dir * -1.0f;
		vec3_t turn(60.0f, -((rand() & 3) + 15.0f), 0.0f);
		side.rotate(turn);
		cartes_2_ypr(&turn, direction);
		side.rotate(turn);
		cartes_2_ypr(&casings->mass.c_rotation, side);
		casings->field_c20 = 0;
	}
	if (!moves.left_shot) {
		moves.left_shot = true;
		left_shot_time = (float)server->loc_time + 0.1f;
	} else {
		moves.left_shot = false;
	}
	if (fire_sound) {
		snd_position(fire_sound, mass.r_position);
		snd_play(fire_sound);
	}
}

void class_1284e8::vf_187()
{
	tmatcher_t matcher;
	float damage = damage_melee * 0.125f;
	vec3_t size = mass.dimensions;
	vec3_t from = get_world_pos();
	vec3_t to;
	mass.axial.matrix.mult_vector(&to, vec3_t(0.0f, 0.0f, 1.0f));
	to *= mass.dimensions[2] * 3.0f;
	to += from;
	matcher.reset_rules(true);
	matcher.deny_ptr(this);
	size[1] -= 25.0f;
	vec3_t hit;
	if (phys_bound_collide(server, from, to, size, &hit, &matcher, &matcher)) {
		const vdatalist_t *list = phys_collide_history(server);
		if (list) {
			for (const vdatalist_t::node_t *pos = list->get_first(); pos; pos = list->get_next(pos)) {
				colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(pos);
				if (!desc)
					continue;
				class_137000 *object = (class_137000 *)desc->entity;
				if (object->type & 2)
					object->vf_102(1, damage, to - from, this, this);
				else
					object->damage(this, 50.0f);
			}
		}
	}
}

void class_1284e8::vf_199(int anim)
{
	switch (anim) {
	case 28:
		flags.idle_pending = true;
		idle_time = (float)server->loc_time + idle_delay;
		return;
	case 33:
		vf_215();
		moves.kick = true;
		kick_time = (float)get_time() + 2.0f;
		combo_step = 1;
		moves.combo = true;
		combo_time = kick_time - 1.983f;
		class_12b838::vf_199(anim);
		break;
	default:
		class_12b838::vf_199(anim);
		break;
	}
}

void class_1284e8::vf_201(int anim)
{
	switch (anim) {
	case 33:
		next_kick_time = (float)server->loc_time + attack_rate;
		break;
	case 17:
		{
			vec3_t direction;
			ypr_2_cartes(&direction, mass.c_rotation);
			vf_182(mass.r_position + direction * 50.0f);
		}
		return;
	case 28:
		next_attack_time = (float)server->loc_time + attack_rate;
		return;
	case 44:
		moves.can_leap = true;
		moves.back_off = true;
		return;
	case 50:
		set_height_scale(1.0f);
		return;
	}
	class_12b838::vf_201(anim);
}

void class_1284e8::vf_191(int type, float damage, const vec3_t &dir, int how, entity_t *who)
{
	if (damage != 0.0f && anim >= 42 && anim <= 44) {
		flags.punch_flash = false;
		punch_flash_time = 1.0f;
		mass.position_velocity[0] = 0.0f;
		mass.position_velocity[1] = 0.0f;
		mass.position_velocity[2] = 0.0f;
	}
	class_12b838::vf_191(type, damage, dir, how, who);
}

void class_1284e8::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &moves, sizeof(moves));
	time = leap_time - now;
	vfs_write(file, &time, sizeof(time));
	time = left_shot_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &combo_step, sizeof(combo_step));
	time = kick_time - now;
	vfs_write(file, &time, sizeof(time));
	time = next_kick_time - now;
	vfs_write(file, &time, sizeof(time));
	time = combo_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &shot_count, sizeof(shot_count));
	vfs_write(file, &casing_offset, sizeof(casing_offset));
	class_12b838::store_user_state(file);
}

void class_1284e8::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &moves, 4);
	vfs_read(file, &leap_time, 4);
	vfs_read(file, &left_shot_time, 4);
	vfs_read(file, &combo_step, 4);
	vfs_read(file, &kick_time, 4);
	vfs_read(file, &next_kick_time, 4);
	vfs_read(file, &combo_time, 4);
	vfs_read(file, &shot_count, 4);
	vfs_read(file, &casing_offset, 12);
	class_12b838::restore_user_state(file);
}

void class_1284e8::vf_205()
{
	float now = (float)server->loc_time;
	leap_time += now;
	left_shot_time += now;
	kick_time += now;
	next_kick_time += now;
	combo_time += now;
	class_12b838::vf_205();
}

void class_1284e8::touch(colldesc_t *desc)
{
	if (anim >= 42 && anim <= 44 && desc && desc->entity == player && !moves.jump_kicked) {
		moves.jump_kicked = true;
		punch_flash_time = server->loc_time;
		punch_flash_pos.set(0.0f, 0.0f, 40.0f);
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		direction *= 800.0f;
		if (player)
			player->vf_102(1, damage_melee, direction, this, this);
	} else {
		class_12b838::touch(desc);
		if (desc->entity == player && !flags.dead) {
			if (player && !vf_158(player->mass.r_position))
				flags.want_turn = true;
			else
				moves.back_off = true;
		}
	}
	if (flags.boss && desc->entity && (desc->entity->type & 2) && (desc->entity->type_user & 0x4000000))
		((class_137000 *)desc->entity)->vf_102(0, 100000.0f, vec3_t(0.0f, 0.0f, 0.0f), this, this);
}

void class_1284e8::draw(const vec3_t &camera)
{
	class_12b838::draw(camera);
	if (flash == true && !flags.dead) {
		sub_1e5e0();
	}
}

void class_1284e8::sub_1e560()
{
	flash_alpha -= (float)server->loc_tdelta * flash_rate;
	if (flash_alpha < 0.0f) {
		flash = false;
		return;
	}
	int i = (int)(flash_alpha * 255.0f);
	unsigned long color = 0xff << 24 | i << 16 | i << 8 | i;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
}

void class_1284e8::sub_1e5e0()
{
	if (flash_shader) {
		matrix_t m;
		m.unify();
		vec3_t position = flash_position;
		m.translate(position);
		m = m * mass.axial.matrix;
		rend_push_mult(&m, &m);
		vec3_t *vertices = flash_vertices;
		vec2_t *uv = flash_uv;
		unsigned long *colors = flash_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, flash_shader, 6, 0, &vertices, &colors, &uv, 0, 0, 0, 0, 0, 0);
		rend_pop();
	}
}

void class_1284e8::vf_207(int event, const monst_event_t *data)
{
	if (flags.dead == true)
		return;
	switch (event) {
	case 2:
		break;
	default:
		class_12b838::vf_207(event, data);
		break;
	}
}

void monst_gatoroid1_e::init()
{
	class_1284e8::init();
	melee_dist = -1.0f;
	moves.two_guns = false;
	attach_model("standard_R", "weapon_right", "models/e02/monst/dragon_right.grn", "models/e02/monst/gatoroid_dragon.shd");
	attach_model("standard_L", "weapon_left", "models/e02/monst/dragon_left.grn", "models/e02/monst/gatoroid_dragon.shd");
	set_alpha(1.0f);
}

void monst_gatoroid2_e::init()
{
	class_1284e8::init();
	muzzle_right.set(8.9f, 12.12f, 35.71f);
	muzzle_right *= scale;
	muzzle_left.set(-11.61f, 12.12f, 16.07f);
	muzzle_left *= scale;
	melee_dist = -1.0f;
	moves.two_guns = false;
	attach_model("standard_R", "weapon_right", "models/e02/monst/dragon_right.grn", "models/e02/monst/gatoroid_dragon.shd");
	attach_model("standard_L", "weapon_left", "models/e02/monst/dragon_left.grn", "models/e02/monst/gatoroid_dragon.shd");
	set_alpha(1.0f);
}

void monst_gatoroid3_e::init()
{
	class_1284e8::init();
	muzzle_right.set(8.0f, 17.6f, 36.0f);
	muzzle_right *= scale;
	muzzle_left.set(-10.4f, 17.6f, 36.0f);
	muzzle_left *= scale;
	casings = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	casings->set_name("casingdebris");
	casings->set_value("auto_reset", "true");
	casings->set_value("number_of_uses", "0");
	casings->set_value("type", "3");
	casings->set_value("start_active", "false");
	casings->sub_65780("force_multiplier", 1.0f);
	casings->sub_65780("amount_min", 1.0f);
	casings->sub_65780("amount_max", 1.0f);
	casings->sub_65780("scale_min", 1.0f);
	casings->sub_65780("scale_max", 1.0f);
	casings->sub_65780("flare_deg", 0.0f);
	casings->particles.sprite_width = 0.2f;
	casings->particles.sprite_height = 0.1f;
	casings->init();
	casing_offset.set(-20.0f, 23.0f, 6.0f);
	casing_right.set(-20.0f, 23.0f, 9.0f);
	casing_left.set(-20.0f, 23.0f, -16.0f);
	casing_dist = 0.0f;
	attach_model("standard_R", "weapon_right", "models/e02/monst/oozie_right.grn", "models/e02/monst/gatoroid_oozie.shd");
	attach_model("standard_L", "weapon_left", "models/e02/monst/oozie_left.grn", "models/e02/monst/gatoroid_oozie.shd");
	set_alpha(1.0f);
}

bool monst_gatoroid3_e::vf_145()
{
	bool result = false;
	bool under = false;
	if (player && player->on_ground && player->field_b7c == 3 && player->field_c10 != 4) {
		float d = (player->mass.r_position[1] - player->mass.dimensions[1]) - (mass.r_position[1] - mass.dimensions[1]);
		if (d > -1.0f && d < 1.0f)
			under = true;
	}
	if (!under)
		result = class_12b838::vf_145();
	return result;
}

void monst_gatoroid3_e::touch(colldesc_t *desc)
{
	if (desc->entity != player) {
		class_1284e8::touch(desc);
		return;
	}
	if (player && player->on_ground && player->field_b7c == 3 && player->field_c10 != 4) {
		float d = (player->mass.r_position[1] - player->mass.dimensions[1]) - (mass.r_position[1] - mass.dimensions[1]);
		if (d > -3.0f && d < 3.0f)
			return;
	}
	class_1284e8::touch(desc);
}

bool monst_gatoroid3_e::vf_202(int new_anim)
{
	bool result = false;
	if (anim == new_anim)
		return false;
	if (new_anim < 60 && new_anim != 18 && anim_handle && !skmod_anim_finished(model_inst, anim_handle)) {
		if (anim != 28)
			result = class_12b838::vf_202(new_anim);
		else if (!flags.idle_pending)
			result = true;
		return result;
	}
	return true;
}

void monst_gatoroid3_e::vf_175()
{
	if (state == 14) {
		next_anim = 28;
		return;
	}
	if (player->on_ground && !vf_156() && !vf_157()) {
		next_anim = 33;
		return;
	}
	sub_1d460();
}

void monst_gatoroid3_e::vf_170()
{
	if (anim == 0 || state == 1) {
		next_anim = 1;
	} else if (state == 2) {
		if (anim != 2 && anim != 3 && anim != 4) {
			int i = rand() % 99;
			if (i < 33)
				next_anim = 2;
			else if (i < 66)
				next_anim = 3;
			else
				next_anim = 4;
			if (vf_206()->get_anim(next_anim, 0))
				return;
		}
		next_anim = 1;
	} else if (state == 3 && next_anim != 41) {
		next_anim = 7;
	}
}

monst_gatoroidB_e::monst_gatoroidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_gatoroidB_e::init()
{
	monst_gatoroid3_e::init();
	drop_health = div_acc(health, spawnscript_count);
}

monst_gatoroidB_e::~monst_gatoroidB_e()
{
}

void monst_gatoroidB_e::destroy()
{
	class_1284e8::destroy();
}

void monst_gatoroidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
		next_attack_time = (float)server->loc_time + 3.0f;
	} else {
		vf_167();
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}

void monst_gatoroidB_e::vf_191(int type, float damage, const vec3_t &dir, int how, entity_t *who)
{
	class_1284e8::vf_191(type, damage, dir, how, who);
	while ((health > 0.0f ? health : 0.0f) < spawnscript_count * drop_health)
		vf_189();
}

void monst_gatoroidB_e::vf_189()
{
	if ((server->flags & 8) && spawnscript_count) {
		spawnscript_count--;
		if (!spawnscript[spawnscript_count])
			return;
		actor_mover_e *object = (actor_mover_e *)srv_spawn_script_ex(server, spawnscript[spawnscript_count], "monst_drop", NET_authority, NET_simulated);
		if (!object)
			return;
		if (object->type_user & 4) {
			object->mass.r_position = mass.r_position;
			object->apply_acceleration(vec3_t(0.0f, 150.0f, 0.0f));
			object->gravity_disabled = false;
			object->mass.steady = false;
			if (object->type_user & 0x10)
				((class_137378 *)object)->field_b38 = mass.r_position;
		}
		v_snprintf(object->name, 63, "drop-%s", object->get_classname());
		srv_replicate(server, object);
	}
	set_value_size("spawnscript", spawnscript_count);
}

void monst_gatoroidB_e::vf_194(bool gib)
{
}
