

// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/pack_color.h"
#include "game/gen/monst_fly_e.h"
#include "game/gen/class_12b838.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdlib.h>
#include "p3/if_rend.h"
#include "game/gen/class_138490.h"
#include "game/ai_server.h"

const char *classname_monst_fly = "monst_fly";

monst_anim_set_t monst_fly_e::anims;

static int def_morph_target_level = 1;

evalue_def_t monst_fly_e::evd_morph_target_level = { class_12b838::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, offsetof(monst_fly_e, morph_target_level), -1, -1, 0, ME_INT, 0 };

void monst_fly_e::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	class_12b838::vf_102(a1, a2, a3, a4, a5);
}

monst_fly_e::monst_fly_e()
{
	alarmed = false;
	alarm_time = 0.0f;
	field_bdc = 2;
	monst_type = 4;
	type_user |= 0x40;
	flags.can_morph = true;
	morph_target_level = def_morph_target_level;
}

monst_fly_e::~monst_fly_e()
{
}

void monst_fly_e::init()
{
	class_12b838::init();
	flags.shrunk = true;
	eye_height = 0.0f;
	field_b60 = 0.0f;
	state_change_time = 3.0f;
	brightness = 1.0f;
	sound = snd_new("sounds/e04/monst/fly.ogg", 5, server);
	shader = mm_precache("shaders/particles/fly.shd");
	morph->target_level = morph_target_level;
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x80, false);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.accept_superset(2, 0x40, true);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x80, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
}

void monst_fly_e::destroy()
{
	class_12b838::destroy();
	if (sound) {
		snd_delete(sound);
		sound = 0;
	}
	if (shader) {
		ci_dec_refs(shader);
		shader = 0;
	}
}

void monst_fly_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (flags.dead) {
		if (sound && snd_playing(sound)) {
			snd_position(sound, mass.r_position);
			if (on_ground) {
				snd_stop(sound);
			} else {
				float rate = 1.0f - ((float)get_time() - alarm_time) * 0.45f;
				snd_rate(sound, __max(0.85f, rate));
			}
		}
	} else if (sound) {
		snd_position(sound, mass.r_position);
		if (!snd_playing(sound))
			snd_play(sound);
	}
}

void monst_fly_e::vf_192(bool a1, bool a2, int a3, int a4)
{
	flags.gibbed = true;
	class_12b838::vf_192(a1, a2, a3, a4);
	mass.coll_matcher.deny_superset(2, 0, false);
	mass.stop_matcher.deny_superset(2, 0, false);
	alarm_time = server->loc_time;
}

vec3_t monst_fly_e::vf_184(int a1)
{
	vec3_t position = mass.r_position;
	if ((float)get_time() > alarm_time || flags.dead) {
		move_speed = 1.0f;
		alarmed = false;
	}
	if (!alarmed) {
		object_e *target = game_module->sub_e6cf0(server)->nearest_target(this);
		if (target && target->get_world_pos().dist_squared(mass.r_position) < 1000.0f * 1000.0f) {
			position = target->get_world_pos();
		} else {
			float sign = (rand() & 1) ? 1.0f : -1.0f;
			position[0] = position[2] = (rand() & 31) * sign + home[0];
			position[1] = 5 - (rand() & 31) + home[1];
		}
	} else {
		float sign = (rand() & 1) ? 1.0f : -1.0f;
		position[0] = position[2] = (rand() & 31) * sign + alert_position[0];
		position[1] = 5 - (rand() & 31) + alert_position[1];
	}
	if (field_b1c)
		field_b20->vf_123(&position);
	return position;
}

void monst_fly_e::vf_149()
{
	if (state < 20) {
		sub_2ea30(0.0f, false);
		vf_154();
		if (anim != 14 && anim != 13 && state != 13 && state != 12) {
			vf_166();
		} else {
			next_state_time = server->loc_time;
		}
	}
}

void monst_fly_e::vf_190(const monst_alert_t *a1)
{
	if (flags.dead == true)
		return;
	if (a1->kind != 3) {
		class_12b838::vf_190(a1);
		return;
	}
	alert_position = a1->position;
	a1->monster->flags.bit_4 = true;
	alarmed = true;
	alarm_time = (float)server->loc_time + 25.0f;
	next_state_time = (float)server->loc_time;
	flags.arrived = true;
	move_speed = 2.5f;
}

bool monst_fly_e::vf_145()
{
	return false;
}

bool monst_fly_e::vf_164()
{
	return false;
}

void monst_fly_e::vf_194(bool a1)
{
	if (!flags.gibbed && death_type != 3) {
		if (!a1 && health > -30.0f)
			return;
		flags.gibbed = true;
		mass.physics = 0;
	}
}

void monst_fly_e::store_user_state(void *a1)
{
	int v1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &alarmed, 1);
	float time = alarm_time - (float)get_time();
	vfs_write(a1, &time, 4);
	vfs_write(a1, &alert_position, 12);
	vfs_write(a1, &brightness, 4);
	class_12c288::store_user_state(a1);
}

void monst_fly_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &alarmed, 1);
	vfs_read(a1, &alarm_time, 4);
	vfs_read(a1, &brightness, 4);
	class_12c288::restore_user_state(a1);
}

void monst_fly_e::vf_205()
{
	alarm_time += get_time();
	class_12b838::vf_205();
}

void monst_fly_e::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
	draw_sprite();
}

void monst_fly_e::draw_sprite()
{
	if (shader) {
		sprite_t sprite;
		sprite.pos.set(0.0f, 0.0f, 0.0f);
		sprite.color = (int)brightness;
		sprite.color = PACK_COLOR(sprite.color, sprite.color, sprite.color, sprite.color);
		sprite.size = 2.0f;
		sprite.rotation = 0.0f;
		sprite.uv0.set(0.0f, 0.0f);
		sprite.uv1.set(1.0f, 1.0f);
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_push_mult(&m, &m);
		rend_sprite(shader, vec3_t(0.0f, 0.0f, 0.0f), 255.0f, 1, &sprite, 0.2f, 0.2f, 0, -1.0f);
		rend_pop();
	}
}

void monst_fly_e::set_alpha(float a1)
{
	brightness = __max(0.0f, __min(255.0f, a1 * 255.0f));
}
