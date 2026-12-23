// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_plasma_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/loop_forever.h"
#include "p3/p3_defs.h"
#include <float.h>
#pragma hdrstop
#include "game/gen/actor_weap_pcannon_e.h"

static weapon_anim_set_t weapon_anims;
static const float CHARGE_TIME = 4.0f;
static const float PROJ_DISTANCE = 10.0f;
const char *classname_actor_weap_pcannon = "actor_weap_pcannon";

actor_weap_pcannon_e::actor_weap_pcannon_e()
{
	dryfire = 0;
	charge_sound = 0;
	discharge_sound = 0;
	attack_sound = 0;
	field_c24 = false;
	charge = 0.0f;
	wanted_charge = 0.0f;
	charge_time = 0.0f;
	proj_damage = 150.0f;
	proj_min_damage = 5.0f;
	proj_ammo_min = 10.0f;
	proj_ammo_rate = 40.0f;
	ammo_charge = 0.025f;
	charge_anim = 0;
	up_charge_anim = 1;
	ladder_right_charge_anim = 2;
	ladder_left_charge_anim = 3;
	ladder_back_charge_anim = 4;
	swing_charge_anim = 5;
	ladder_right_idle_anim = 6;
	ladder_left_idle_anim = 7;
	ladder_back_idle_anim = 8;
	attack_anim = 9;
	weak_attack_anim = 10;
	up_attack_anim = 11;
	up_weak_attack_anim = 12;
	ladder_left_attack_anim = 13;
	ladder_right_attack_anim = 14;
	ladder_left_weak_attack_anim = 15;
	ladder_right_weak_attack_anim = 16;
	ladder_back_attack_anim = 17;
	ladder_back_weak_attack_anim = 18;
	swing_attack_anim = 19;
	swing_weak_attack_anim = 20;
	crouch_attack_anim = 21;
	crouch_weak_attack_anim = 22;
	idle_kind = -1;
	cur_charge_anim = -1;
	open_anim = 0;
	closed_anim = 0;
	opening_anim = 0;
	closing_anim = 0;
	chamber_anim = 0;
	chamber_data = 0;
	discharged = false;
	next_shake = 0.0f;
	cooldown = 0.0f;
}

actor_weap_pcannon_e::~actor_weap_pcannon_e()
{
}

void actor_weap_pcannon_e::vf_140(const char *key, def_obj_t *def)
{
	class_131598::vf_140(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("proj_min_damage", key) == 0) {
		proj_min_damage = def->get_real(key, -1);
	} else if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
	} else if (strcmp("proj_ammo_min", key) == 0) {
		proj_ammo_min = def->get_real(key, -1);
	} else if (strcmp("proj_ammo_rate", key) == 0) {
		float rate = def->get_real(key, -1);
		proj_ammo_rate = rate;
		if (!(rate > 0.0f))
			rate = 0.0001f;
		ammo_charge = 1.0f / rate;
	} else if (strcmp("anim_class", key) == 0) {
		switch (def->get_int(key, -1)) {
		case 0:
			anim_class = "single";
			break;
		case 1:
			anim_class = "heavy";
			break;
		case 2:
			anim_class = "throw";
			break;
		}
	}
}

void actor_weap_pcannon_e::init()
{
	class_131598::init();
	if (snd_new) {
		dryfire = snd_new("sounds/e05/weap/pc_dryfire.ogg", 0, (entity_proc_t *)-1);
		charge_sound = snd_new("sounds/e05/weap/pc_charge.ogg", 0, (entity_proc_t *)-1);
		discharge_sound = snd_new("sounds/e05/weap/pc_discharge.ogg", 0, (entity_proc_t *)-1);
		attack_sound = snd_new("sounds/e05/weap/pc_attack.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	vf_144(&weapon_anims, "pcannon_anims");
	sub_51110("pcannon_desc");
	open_anim = skmod_load_animation("models/e05/weap/pcannon_open.grn");
	closed_anim = skmod_load_animation("models/e05/weap/pcannon_closed.grn");
	opening_anim = skmod_load_animation("models/e05/weap/pcannon_opening.grn");
	closing_anim = skmod_load_animation("models/e05/weap/pcannon_closing.grn");
	srv_kill(server, game_module->sub_e90e0(server, "scripts/proj/plasma.sc", 0));
}

void actor_weap_pcannon_e::destroy()
{
	class_131598::destroy();
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	if (charge_sound)
		snd_delete(charge_sound);
	charge_sound = 0;
	if (discharge_sound)
		snd_delete(discharge_sound);
	discharge_sound = 0;
	if (attack_sound)
		snd_delete(attack_sound);
	attack_sound = 0;
	if (open_anim)
		skmod_unload_animation(open_anim);
	open_anim = 0;
	if (closed_anim)
		skmod_unload_animation(closed_anim);
	closed_anim = 0;
	if (opening_anim)
		skmod_unload_animation(opening_anim);
	opening_anim = 0;
	if (closing_anim)
		skmod_unload_animation(closing_anim);
	closing_anim = 0;
	weapon_anims.release();
}

void actor_weap_pcannon_e::c_handler()
{
	if (owner) {
		sub_587f0();
		sub_550a0();
		run_ladder();
		class_131598::c_handler();
		if (state == 6) {
			draw_enabled = true;
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_pcannon_e::sub_550a0()
{
	if (state != WPS_IDLE && state != WPS_ATTACKING) {
		if (state == WPS_HOLSTERING && anim_done == true) {
			state = WPS_NONE;
			status &= ~WPF_DRAWN;
		}
	} else {
		if (!(command & WPF_DRAWN)) {
			if (vf_135(WPS_HOLSTERING)) {
				state = WPS_HOLSTERING;
			}
		}
	}
}

void actor_weap_pcannon_e::pre_draw()
{
	class_131598::pre_draw();
	run();
}

void actor_weap_pcannon_e::run_ladder()
{
	if (pose.ladder == true) {
		int kind;
		int variant;
		if (pose.ladder_back == true) {
			variant = ladder_back_idle_anim;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = ladder_left_idle_anim;
			kind = 0;
		} else {
			variant = ladder_right_idle_anim;
			kind = 1;
		}
		if (state == WPS_IDLE) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind != idle_kind)
					vf_135(WPS_ATTACKING, variant);
				else if (anim_done == true)
					vf_138();
			} else {
				vf_135(WPS_ATTACKING, variant);
			}
			idle_kind = kind;
		}
	} else if (idle_kind >= 0) {
		idle_kind = -1;
		vf_139(0.1f, true);
	}
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_pcannon_e::sub_587f0()
{
	int old = state;
	if (!old) {
		if (WPF_DRAWN & command) {
			if (vf_135(WPS_UNHOLSTERING)) {
				draw_enabled = true;
				state = WPS_UNHOLSTERING;
				status |= WPF_DRAWN;
			}
		}
	} else {
		if (old == WPS_UNHOLSTERING && anim_done == true) {
			vf_135(WPS_IDLE);
			state = WPS_IDLE;
		}
	}
}

void actor_weap_pcannon_e::run()
{
	vec3_t offset(0.0f, 0.0f, 0.0f);
	vec3_t pos, dir;
	bool fire = true;
	float time = get_time();

	now = get_time();
	cooldown = __max(0.0f, cooldown - (float)server->loc_tdelta);
	float idle_time = now - last_shot;
	vf_133(&pos, offset);
	vf_132(&dir);
	pos += dir * charge * PROJ_DISTANCE;
	status &= ~WPF_FIRE;
	if (cooldown <= 0.0f && owner && command & WPF_FIRE && owner->type & 2 && owner->type_user & 0x10) {
		int rounds = 0;
		bool empty = false;
		fire = false;
		status |= WPF_FIRE;
		charge_time += (float)server->loc_tdelta;
		wanted_charge = __min(1.0f, charge_time / CHARGE_TIME) - charge;
		if (charge < ammo_charge) {
			int got = ((class_137378 *)owner)->vf_137(weapon_ammo[weapon], (int)proj_ammo_min);
			if (got == proj_ammo_min)
				charge = __max(wanted_charge, ammo_charge);
			else
				empty = true;
		} else {
			while (wanted_charge >= ammo_charge) {
				wanted_charge -= ammo_charge;
				rounds++;
			}
			int got = ((class_137378 *)owner)->vf_137(weapon_ammo[weapon], rounds);
			if (got)
				charge += got * ammo_charge;
		}
		if (empty) {
			if (dryfire && !snd_playing(dryfire)) {
				snd_position(dryfire, get_world_pos());
				snd_play(dryfire);
			}
			game_module->sub_e89a0(0.0f, 2000.0f, 0.05f);
			vf_129();
			fire = true;
			wanted_charge = 0.0f;
		}
		if (charge > 0.0f) {
			if (charge_sound)
				snd_position(charge_sound, get_world_pos());
			if (charge_sound && !(old_command & WPF_FIRE) && !snd_playing(charge_sound))
				snd_play(charge_sound);
			if (model_inst && opening_anim && chamber_data != opening_anim && chamber_data != open_anim) {
				if (chamber_anim)
					skmod_remove_anim(model_inst, chamber_anim);
				chamber_anim = skmod_add_animation(model_inst, opening_anim);
				if (chamber_anim) {
					skmod_set_anim_parm(model_inst, chamber_anim, 6, 0.0);
					skmod_set_anim_parm(model_inst, chamber_anim, 8, 0.0);
					skmod_set_anim_parm(model_inst, chamber_anim, 3, 1.0);
				}
				chamber_data = opening_anim;
			}
		}
		actor_proj_plasma_e *ball = (actor_proj_plasma_e *)projectiles.get_first();
		if (!ball && charge > 0.0f)
			ball = new_projectile();
		if (ball) {
			ball->mass.r_position = pos;
			ball->set_transforms_dirty();
			if (time > next_shake) {
				vec3_t shake(0.0f, 0.0f, 1.0f);
				shake.rotate_yaw_rad(DEG2RAD((float)(rand() % 360)));
				float force = charge * 15000.0f;
				shake *= force;
				game_module->sub_e89a0(shake[0], shake[2], 0.01f);
				next_shake = time + 0.01f;
			}
			float damage = (proj_damage - proj_min_damage) * charge + proj_min_damage;
			if (game_module->state->stats.power[2] > 0.0f)
				ball->vf_131("proj_damage", damage * power_scale);
			else
				ball->vf_131("proj_damage", damage);
			ball->vf_131("scale", __max(0.1f, damage / proj_damage));
			if (ball->sound)
				snd_volume(ball->sound, __max(0.3f, damage / proj_damage));
			if (charge_time > CHARGE_TIME * 0.5f)
				ball->vf_131("finger_total", (float)(int)(charge_time * 3.0f));
			else
				ball->vf_131("finger_total", 0.0f);
			ball->sub_39000((entity_t *)owner, 0.2f, true, true);
			ball->sub_39000(this, 0.2f, true, true);
			run_charge_anim();
			if (open_anim && chamber_data != open_anim && (!chamber_anim || skmod_anim_finished(model_inst, chamber_anim))) {
				if (chamber_anim)
					skmod_remove_anim(model_inst, chamber_anim);
				chamber_anim = skmod_add_animation(model_inst, open_anim);
				if (chamber_anim) {
					skmod_set_anim_parm(model_inst, chamber_anim, 3, loop_forever);
					skmod_set_anim_parm(model_inst, chamber_anim, 6, 0.0);
					skmod_set_anim_parm(model_inst, chamber_anim, 8, 0.0);
				}
				chamber_data = open_anim;
			}
		}
	} else if (state == WPS_ATTACKING) {
		status |= WPF_FIRE;
		if (anim_done == true) {
			if (!(idle_time > idle_delay) && command & WPF_DRAWN) {
				vf_138();
			} else {
				if (!pose.ladder)
					vf_139(0.1f, true);
				state = WPS_IDLE;
			}
		}
	}
	if (charge > 0.0f && (fire || discharged))
		launch(pos, dir);
}

void actor_weap_pcannon_e::launch(const vec3_t &pos, const vec3_t &dir)
{
	int variant;
	actor_proj_plasma_e *ball;
	vec3_t velocity;

	projectiles.pos = projectiles.list.get_first();
	ball = projectiles.pos ? (actor_proj_plasma_e *)projectiles.list.get_ptr(projectiles.pos) : 0;
	if (!ball) {
		discharged = false;
		return;
	}
	status |= WPF_FIRE;
	if (charge > 0.5f)
		variant = attack_anim;
	else
		variant = weak_attack_anim;
	if (pose.ladder) {
		if (pose.ladder_back && charge > 0.5f)
			variant = ladder_back_attack_anim;
		else if (pose.ladder_back)
			variant = ladder_back_weak_attack_anim;
		else if (pose.ladder_left && charge > 0.5f)
			variant = ladder_left_attack_anim;
		else if (pose.ladder_left)
			variant = ladder_left_weak_attack_anim;
		else if (charge > 0.5f)
			variant = ladder_right_attack_anim;
		else
			variant = ladder_right_weak_attack_anim;
	} else if (pose.swinging == true) {
		if (charge > 0.5f)
			variant = swing_attack_anim;
		else
			variant = swing_weak_attack_anim;
	} else if (pose.up && charge > 0.5f) {
		variant = up_attack_anim;
	} else if (pose.up) {
		variant = up_weak_attack_anim;
	} else if (pose.crouched && charge > 0.5f) {
		variant = crouch_attack_anim;
	} else if (pose.crouched) {
		variant = crouch_weak_attack_anim;
	}
	projectiles.pos = projectiles.list.get_first();
	ball = (actor_proj_plasma_e *)projectiles.list.get_ptr(projectiles.pos);
	if (owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t recoil;
		((actor_player_e *)owner)->sub_7efc0(&recoil);
		game_module->sub_e89a0((charge < 0.3f ? 0.3f : charge) * recoil[0] * 15000.0f, recoil[1] * (charge < 0.3f ? 0.3f : charge) * 15000.0f, 0.05f);
	}
	skmod_model_t *model = vf_142();
	if (model && cur_anim)
		skmod_set_anim_parm(model, cur_anim, 4, 1.0);
	ball->vf_133(0);
	ball->vf_131("destroy_time", (float)server->loc_time + 5.0f);
	ball->exploded = false;
	if (discharged) {
		if (discharge_sound)
			snd_play(discharge_sound);
		if (owner && owner->type & 2) {
			vec3_t force(0.0f, 0.0f, 0.0f);
			((class_137000 *)owner)->vf_102(7, (float)((game_module->state->difficulty + 1) * 5), force, this, this);
		}
		srv_kill(server, ball);
		if (projectiles.list.get_count())
			projectiles.list.remove_first();
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			if (strcmp("actor_debris", debris->get_classname()) == 0) {
				debris->sub_655b0("sparks");
				debris->sub_65780("force_multiplier", 1.5f);
				debris->sub_65780("amount_min", 15.0f);
				debris->sub_65780("amount_max", 20.0f);
				debris->sub_65780("scale_min", 0.4f);
				debris->sub_65780("scale_max", 0.6f);
				debris->sub_65780("flare_deg", 360.0f);
				debris->sub_66250("shaders/particles/spark.shd");
				debris->particles.oriented = true;
				debris->mass.r_position = ball->get_world_pos();
			}
			debris->init();
		}
		discharged = false;
		charge_time = 0.0f;
		cooldown = 2.0f;
	} else {
		get_launch_velocity(&velocity, dir);
		velocity += dir * ((1.0f - charge) * 200.0f + 300.0f);
		ball->apply_acceleration(velocity);
		if (attack_sound)
			snd_play(attack_sound);
	}
	if (closing_anim) {
		if (chamber_anim)
			skmod_remove_anim(model_inst, chamber_anim);
		chamber_anim = skmod_add_animation(model_inst, closing_anim);
		if (chamber_anim) {
			skmod_set_anim_parm(model_inst, chamber_anim, 6, 0.0);
			skmod_set_anim_parm(model_inst, chamber_anim, 8, 0.0);
			skmod_set_anim_parm(model_inst, chamber_anim, 3, 1.0);
		}
		chamber_data = closing_anim;
	}
	if (charge_sound && snd_playing(charge_sound))
		snd_stop(charge_sound);
	vf_135(WPS_ATTACKING, variant);
	charge = 0.0f;
	wanted_charge = 0.0f;
	charge_time = 0.0f;
	last_shot = now;
	state = WPS_ATTACKING;
}

void actor_weap_pcannon_e::vf_133(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "fire");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

actor_proj_plasma_e *actor_weap_pcannon_e::new_projectile()
{
	vec3_t offset(0.0f, 0.0f, 0.0f);
	vec3_t pos, dir;

	vf_133(&pos, offset);
	vf_132(&dir);
	actor_proj_plasma_e *ball = (actor_proj_plasma_e *)srv_spawn_script(server, "scripts/proj/plasma.sc", 0);
	if (ball && ball->type & 2 && ball->type_user & 0x400) {
		ball->mass.r_position = pos;
		ball->sub_39980(sub_510f0());
		sub_51000(ball);
		if (ball->get_classname() == classname_actor_proj_plasma)
			ball->exploded = true;
	}
	return ball;
}

void actor_weap_pcannon_e::draw(const vec3_t &camera)
{
	class_131598::draw(camera);
	projectiles.pos = projectiles.list.get_first();
	if (projectiles.pos) {
		actor_proj_plasma_e *ball = (actor_proj_plasma_e *)projectiles.list.get_ptr(projectiles.pos);
		if (ball) {
			vec3_t offset(0.0f, 0.0f, 0.0f);
			vec3_t pos, dir;
			vf_133(&pos, offset);
			vf_132(&dir);
			ball->mass.r_position = pos + dir * charge * PROJ_DISTANCE;
			ball->set_transforms_dirty();
			if (ball->get_classname() == classname_actor_proj_plasma)
				ball->sub_4e680();
		}
	}
}

void actor_weap_pcannon_e::vf_128()
{
	precache_sound("sounds/e01/weap/ge_dryfire.ogg", 0);
	precache_sound("sounds/e05/weap/pc_dryfire.ogg", 0);
	precache_sound("sounds/e05/weap/pc_charge.ogg", 0);
	precache_sound("sounds/e05/weap/pc_discharge.ogg", 0);
	precache_sound("sounds/e05/weap/pc_attack.ogg", 0);
}

void actor_weap_pcannon_e::get_launch_velocity(vec3_t *velocity, const vec3_t &dir)
{
	sub_516b0(velocity);
	if (velocity->length_squared() < 1.0f) {
		velocity->set(0.0f, 0.0f, 0.0f);
		return;
	}
	vec3_t v = *velocity;
	vec3_t d = dir;
	v.normalize();
	d.normalize();
	float f = vec3_dot(v, d);
	if (f <= 0.0f) {
		velocity->set(0.0f, 0.0f, 0.0f);
		return;
	}
	*velocity = d * (velocity->length() * f);
}

void actor_weap_pcannon_e::run_charge_anim()
{
	int variant = charge_anim;

	if (pose.ladder == true) {
		if (pose.ladder_back == true)
			variant = ladder_back_charge_anim;
		else if (pose.ladder_left == true)
			variant = ladder_left_charge_anim;
		else
			variant = ladder_right_charge_anim;
	} else if (pose.swinging) {
		variant = swing_charge_anim;
	} else if (pose.up) {
		variant = up_charge_anim;
	}
	if (cur_charge_anim != variant || anim_done) {
		cur_charge_anim = variant;
		vf_135(WPS_ATTACKING, variant);
	}
	skmod_model_t *model = vf_142();
	if (model && cur_anim)
		skmod_set_anim_parm(model, cur_anim, 4, charge);
}
