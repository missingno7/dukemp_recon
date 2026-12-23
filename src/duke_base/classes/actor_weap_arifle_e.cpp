// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_weap_arifle_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_arifle = "actor_weap_arifle";

actor_weap_arifle_e::actor_weap_arifle_e()
{
	attack_loop = 0;
	attack_end = 0;
	loop_state = 0;
	dryfire = 0;
	spin_up_sound = 0;
	spin_down_sound = 0;
	spinning = false;
	next_dryfire = 0.0f;
	loop_stop_time = 0.0f;
	rounds = 0;
	spin = 0.0f;
	spun_up = false;
	spin_up_time = 0.0f;
	casings = 0;
	smoke = 0;
	flash.shader = 0;
	flash.active = false;
	flash.texcoords[0].set(0.0f, 0.0f);
	flash.texcoords[1].set(1.0f, 0.0f);
	flash.texcoords[2].set(0.0f, 1.0f);
	flash.texcoords[3].set(1.0f, 0.0f);
	flash.texcoords[4].set(1.0f, 1.0f);
	flash.texcoords[5].set(0.0f, 1.0f);
	flash.colors[0] = 0xffffffff;
	flash.colors[1] = 0xffffffff;
	flash.colors[2] = 0xffffffff;
	flash.colors[3] = 0xffffffff;
	flash.colors[4] = 0xffffffff;
	flash.colors[5] = 0xffffffff;
	light_offset.set(0.0f, 0.0f, 0.0f);
	light_dir_offset = 0.0f;
	proj_damage = 5.0f;
	shot_time = 1.0f;
	rounds_per_sec = 1;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	casing_dir_offset = 0.0f;
	smoke_offset.set(0.0f, 0.0f, 0.0f);
	smoke_dir_offset = 0.0f;
	launch_offset.set(0.0f, 0.0f, 0.0f);
	launch_dir_offset = 0.0f;
	cone_ang_start = 15.0f;
	cone_ang_end = 0.0f;
	cone_ang_time = 10.0f;
	cone_time = cone_ang_time;
	attack_anim = 0;
	field_d30 = 1;
	field_d34 = 2;
	field_d38 = 3;
	field_d3c = 4;
	field_d40 = 5;
	field_d44 = 6;
	field_d48 = 7;
	field_d4c = 8;
	field_d50 = 9;
	idle_kind = -1;
	field_d58 = 0;
	field_d5c = 1;
	flare = 0;
	flare_end = 0.0;
	burst = 0;
}

actor_weap_arifle_e::~actor_weap_arifle_e()
{
}

void actor_weap_arifle_e::destroy()
{
	class_131598::destroy();
	if (flash.shader)
		ci_dec_refs(flash.shader);
	flash.shader = 0;
	if (attack_loop)
		snd_delete(attack_loop);
	attack_loop = 0;
	if (attack_end)
		snd_delete(attack_end);
	attack_end = 0;
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	if (spin_up_sound)
		snd_delete(spin_up_sound);
	spin_up_sound = 0;
	if (spin_down_sound)
		snd_delete(spin_down_sound);
	spin_down_sound = 0;
	if (flare)
		skmod_free(flare);
	flare = 0;
	weapon_anims.release();
}

void actor_weap_arifle_e::vf_140(const char *key, def_obj_t *def)
{
	class_131598::vf_140(key, def);
	if (strcmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	} else if (strcmp("launch_offset", key) == 0) {
		launch_offset = def->get_point(key, -1);
	} else if (strcmp("launch_dir_offset", key) == 0) {
		launch_dir_offset = def->get_real(key, -1);
	} else if (strcmp("muzzle_light_offset", key) == 0) {
		light_offset = def->get_point(key, -1);
	} else if (strcmp("muzzle_light_dir_offset", key) == 0) {
		light_dir_offset = def->get_real(key, -1);
	} else if (strcmp("smoke_offset", key) == 0) {
		smoke_offset = def->get_point(key, -1);
	} else if (strcmp("smoke_dir_offset", key) == 0) {
		smoke_dir_offset = def->get_real(key, -1);
	} else if (strcmp("casing_offset", key) == 0) {
		casing_offset = def->get_point(key, -1);
	} else if (strcmp("casing_dir_offset", key) == 0) {
		casing_dir_offset = def->get_real(key, -1);
	} else if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
	} else if (strcmp("cone_ang_start", key) == 0) {
		cone_ang_start = def->get_real(key, -1);
	} else if (strcmp("cone_ang_end", key) == 0) {
		cone_ang_end = def->get_real(key, -1);
	} else if (strcmp("cone_ang_time", key) == 0) {
		cone_ang_time = def->get_real(key, -1);
	} else if (strcmp("spin_up_time", key) == 0) {
		spin_up_time = def->get_real(key, -1);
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
	} else if (strcmp("rounds_per_sec", key) == 0) {
		rounds_per_sec = def->get_int(key, -1);
		if (rounds_per_sec < 1)
			rounds_per_sec = 1;
		shot_time = 1.0f / rounds_per_sec;
	}
}

void actor_weap_arifle_e::init()
{
	entity_base_t *child;

	class_131598::init();
	if (snd_new) {
		attack_loop = snd_new("sounds/e02/weap/ar_attack_loop.ogg", 4, (entity_proc_t *)-1);
		attack_end = snd_new("sounds/e02/weap/ar_attack_end.ogg", 0, (entity_proc_t *)-1);
		dryfire = snd_new("sounds/e02/weap/ar_dryfire.ogg", 0, (entity_proc_t *)-1);
	}
	weapon_anims.add_ref();
	vf_144(&weapon_anims, "arifle_anims");
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "casingdebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			casings = (actor_debris_e *)child;
			casings->force_multiplier = 2.0f;
			casings->field_c00 = 0.5f;
			casings->amount_min = 100;
			casings->amount_max = 100;
			casings->field_c0c = 1.0f;
			casings->field_c10 = 1.0f;
			casings->flare_degree = 15.0f;
			casings->particles.sprite_width = 0.3f;
			casings->particles.sprite_height = 0.1f;
			casings->sub_662c0(-1080.0f, 1080.0f);
			break;
		}
	}
	for (child = child_list; child; child = child->next_in_context) {
		if (child->type & 2 && stricmp(child->name, "smokedebris") == 0 && strcmp("actor_debris", child->get_classname()) == 0) {
			smoke = (actor_debris_e *)child;
			smoke->sub_65780("force_multiplier", 1.0f);
			smoke->sub_65780("amount_min", 1.0f);
			smoke->sub_65780("amount_max", 1.0f);
			smoke->sub_65780("scale_min", 2.0f);
			smoke->sub_65780("scale_max", 2.0f);
			smoke->sub_65780("flare_deg", 10.0f);
			break;
		}
	}
	sub_51110("arifle_desc");
	flash.shader = mm_precache("shaders/effects/arflash.shd");
	flare = skmod_alloc("models/e01/weap/arifle_flare.grn", 0, 0);
	if (flare) {
		int count = skmod_get_part_count(flare);
		for (int i = 0; i < count; i++) {
			const char *part = skmod_get_part_name(flare, i);
			if (stricmp(part, "asflare_mid") == 0)
				skmod_set_shader_by_name(flare, "models/e01/weap/asflare_mid.shd", i);
			else if (stricmp(part, "asflare_round") == 0)
				skmod_set_shader_by_name(flare, "models/e01/weap/asflare_round.shd", i);
		}
	}
	set_part_skin_by_name("arifle_ammo_box", "models/e02/weap/arifle_ammo_box.shd");
	entity_t *bullet = game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		srv_kill(server, bullet);
	}
}

void actor_weap_arifle_e::post_init()
{
	object_e::post_init();
}

void actor_weap_arifle_e::c_handler()
{
	class_131598::c_handler();
	if (owner) {
		if (cone_time > 0.0f) {
			float frame_time = server->loc_tdelta;
			cone_time -= frame_time;
			if (cone_time <= 0.0f)
				cone_time = 0.0f;
		}
		sub_56160();
		sub_550a0();
		sub_52740();
		sub_52440();
		sub_52370();
		sub_53570();
		if (state == WPS_ATTACKING)
			draw_enabled = true;
	}
}

// Every weapon has its own copy; the linker folded them to one (0x56160).
void actor_weap_arifle_e::sub_56160()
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
			state = WPS_IDLE;
		}
	}
}

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_arifle_e::sub_550a0()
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

void actor_weap_arifle_e::pre_draw()
{
	entity_t::pre_draw();
	sub_52800();
	if (rounds > 0) {
		sub_52bf0(rounds);
		burst -= rounds;
		rounds = 0;
	}
}

void actor_weap_arifle_e::sub_52370()
{
	if (pose.ladder == true) {
		int variant;
		int kind;
		if (pose.ladder_back == true) {
			variant = field_d48;
			kind = 2;
		} else if (pose.ladder_left == true) {
			variant = field_d38;
			kind = 0;
		} else {
			variant = field_d40;
			kind = 1;
		}
		if (state == WPS_IDLE) {
			if (idle_kind >= 0 && idle_kind <= 2) {
				if (kind == idle_kind) {
					if (anim_done == true)
						vf_138();
				} else {
					vf_135(WPS_ATTACKING, variant);
				}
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

void actor_weap_arifle_e::sub_52440()
{
	bool firing = false;

	if (command & WPF_FIRE || burst > 0)
		firing = true;
	if (firing) {
		if (!(old_command & WPF_FIRE) && burst <= 0) {
			light_state = 0;
			light_time = now + 0.05f;
		}
		spin += (float)server->loc_tdelta;
	} else {
		spin -= (float)server->loc_tdelta * 0.5f;
		if (loop_state < 3)
			loop_state = 3;
	}
	if (spin >= spin_up_time) {
		spin = spin_up_time;
		spun_up = true;
		if (loop_state == 1) {
			loop_state = 2;
			if (attack_loop && !snd_playing(attack_loop))
				snd_play(attack_loop);
		}
	} else {
		cone_time = cone_ang_time;
		spun_up = false;
		if (spin < 0.0f)
			spin = 0.0f;
	}
	if (state == WPS_IDLE && firing == true && !spun_up) {
		vf_135(WPS_ATTACKING, attack_variant());
		state = WPS_SPINUP;
		status |= WPF_FIRE;
		if (spin_down_sound && snd_playing(spin_down_sound))
			snd_stop(spin_down_sound);
		if (spin_up_sound)
			snd_play(spin_up_sound);
		if (!spinning)
			spinning = true;
	} else if ((state == WPS_SPINUP || state == WPS_IDLE) && firing == true) {
		if (anim_done == true)
			vf_138();
		if (spun_up == true && state != WPS_ATTACKING) {
			state = WPS_ATTACKING;
			last_shot = now - (shot_time + 0.001f);
		}
	} else if (state == WPS_SPINUP && !firing) {
		state = WPS_SPINDOWN;
		if (spin_up_sound && snd_playing(spin_up_sound))
			snd_stop(spin_up_sound);
		if (spin_down_sound)
			snd_play(spin_down_sound);
		vf_138();
	}
}

void actor_weap_arifle_e::sub_52740()
{
	bool firing = false;

	if (command & WPF_FIRE || burst > 0)
		firing = true;
	if (state == WPS_SPINDOWN && !firing) {
		if (now - last_shot > 1.0f) {
			if (!pose.ladder)
				vf_139(0.1f, true);
			state = WPS_IDLE;
		}
	} else if (state == WPS_SPINDOWN && firing == true) {
		state = WPS_SPINUP;
	}
	switch (state) {
	case WPS_IDLE:
	case WPS_SPINDOWN:
		if (spinning == true && !firing && spin == 0.0f)
			spinning = false;
		break;
	}
}

void actor_weap_arifle_e::sub_52800()
{
	if (state == WPS_ATTACKING) {
		now = get_time();
		if (command & WPF_FIRE)
			burst = 5;
		float delta = now - last_shot;
		if (delta >= shot_time && (command & WPF_FIRE || burst > 0)) {
			status |= WPF_FIRE;
			rounds = rounds_per_sec * delta;
			last_shot = now - (delta - rounds * shot_time);
			if (owner->type & 2 && owner->type_user & 0x10) {
				rounds = ((class_137378 *)owner)->vf_137(weapon_ammo[weapon], rounds);
				if (!rounds) {
					burst = 0;
					if (now >= next_dryfire) {
						next_dryfire = now + 0.1f;
						if (dryfire)
							snd_play(dryfire);
						game_module->sub_e89a0(0.0f, 2000.0f, 0.05f);
						vf_129();
					}
					if (loop_state < 3)
						loop_state = 3;
					last_shot = now;
					return;
				}
			}
			vf_135(WPS_ATTACKING, attack_variant());
			loop_state = 1;
		} else {
			if (!(command & WPF_FIRE) && burst <= 0)
				last_shot = now;
			if (anim_done == true) {
				state = WPS_SPINDOWN;
				if (spin_up_sound && snd_playing(spin_up_sound))
					snd_stop(spin_up_sound);
				if (spin_down_sound)
					snd_play(spin_down_sound);
				if (delta > idle_delay || !(command & WPF_DRAWN)) {
					if (!pose.ladder)
						vf_139(0.1f, true);
				} else {
					vf_138();
				}
			}
		}
	}
}

void actor_weap_arifle_e::vf_133(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		update_transforms();
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
			mass.axial.matrix.mult_point(out);
		}
	}
}

void actor_weap_arifle_e::vf_146(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		update_transforms();
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone != -1) {
			matrix_t m;
			*out = offset;
			skmod_get_bone_transform(model_inst, bone, &m);
			m.mult_point(out);
		}
	}
}

void actor_weap_arifle_e::sub_52bf0(int count)
{
	vec3_t dir;

	vf_132(&dir);
	if (count && owner && owner->type & 2 && owner->type_user & 0x100) {
		vec3_t push;
		((actor_player_e *)owner)->sub_7efc0(&push);
		game_module->sub_e89a0(push[0] * 8000.0f, push[1] * 8000.0f, 0.03f);
	}
	for (int i = 0; i < count; i++) {
		entity_t *entity = game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
		if (entity) {
			entity->init();
			if (entity->type & 2 && entity->type_user & 0x400) {
				class_12d858 *projectile = (class_12d858 *)entity;
				float cone;
				float angle;

				if (pose.field_2 == true)
					cone_time = cone_ang_time;
				cone = cone_ang_start - cone_ang_end;
				if (cone_ang_time <= 0.0f)
					cone = 0.0f;
				else
					cone = cone * (cone_time / cone_ang_time) + cone_ang_end;
				int range = cone * 100.0f;
				if (range > 0)
					angle = (rand() % range) * 0.01f;
				else
					angle = 0.0f;
				vec3_t up(0.0f, 0.0f, 1.0f);
				vec3_t rotation(0.0f, 0.0f, rand() % 360);
				up.rotate_yaw(angle);
				up.rotate(rotation);
				cartes_2_ypr(&rotation, dir);
				up.rotate(rotation);
				sub_508f0(&projectile->mass.r_position);
				projectile->mass.position_velocity = up * 200.0f;
				projectile->sub_39000((entity_t *)owner, 0.2f, true, false);
				if (game_module->state->stats.power[2] > 0.0f)
					projectile->vf_131("proj_damage", proj_damage * power_scale);
				else
					projectile->vf_131("proj_damage", proj_damage);
				projectile->sub_39980(sub_510f0());
				projectile->field_bcc = 1.5f;
				projectile->handler();
			}
		}
	}
	if (light_state == 0) {
		light_state = 1;
		light_time = now + 0.05f;
	}
	vf_133(&light_position, light_offset);
	light_position += dir * light_dir_offset;
	mass.axial.inverse.mult_point(&light_position, light_position);
	flash.end_time = now + 0.1f;
	flash.active = true;
	flash.position_valid = false;
	flare_end = server->loc_time + 0.05f;
	if (casings) {
		casings->activate.send(sid, uid, 1);
		vf_133(&casings->mass.r_position, casing_offset);
		casings->mass.r_position += dir * casing_dir_offset;
		mass.axial.inverse.mult_point(&casings->mass.r_position, casings->mass.r_position);

		vec3_t up(0.0f, 0.0f, 1.0f);
		vec3_t back = dir * -1.0f;
		vec3_t rotation(60.0f, rand() % 15 + 15.0f, 0.0f);
		up.rotate(rotation);
		cartes_2_ypr(&rotation, back);
		up.rotate(rotation);
		cartes_2_ypr(&casings->mass.c_rotation, up);
		if (pose.up == true)
			casings->field_c20 = 90.0f;
		else
			casings->field_c20 = 0.0f;
		int amount = count > 2 ? 2 : count;
		casings->amount_min = amount;
		casings->amount_max = amount;
	}
	if (smoke) {
		smoke->activate.send(sid, uid, 1);
		vf_132(&dir);
		vf_133(&smoke->mass.r_position, smoke_offset);
		smoke->mass.r_position += dir * smoke_dir_offset;
		mass.axial.inverse.mult_point(&smoke->mass.r_position, smoke->mass.r_position);
	}
}

void actor_weap_arifle_e::draw(const vec3_t &camera)
{
	class_131598::draw(camera);
	if (server->loc_time < flare_end) {
		sub_53300();
	}
}

void actor_weap_arifle_e::vf_128()
{
	sub_51500("shaders/particles/explo.shd");
	sub_51500("shaders/particles/bullet_casing.shd");
	sub_51500("shaders/particles/glopptest.shd");
	sub_51500("shaders/particles/smoke1.shd");
	sub_51500("shaders/particles/spark1.shd");
	sub_51500("scripts/explosions/decal1.sc");
	sub_51500("shaders/effects/arflash.shd");
	precache_sound("sounds/e01/weap/ric1.ogg", 1);
	precache_sound("sounds/e01/weap/ric2.ogg", 1);
	precache_sound("sounds/e01/weap/ge_dryfire.ogg", 0);
	precache_sound("sounds/e02/weap/ar_attack_loop.ogg", 0);
	precache_sound("sounds/e02/weap/ar_attack_end.ogg", 0);
	precache_sound("sounds/e02/weap/ar_spin.ogg", 4);
}

void actor_weap_arifle_e::sub_53300()
{
	if (flare) {
		vec3_t dir, pos, ypr;
		matrix_t m, spin_matrix, light_matrix;
		float offset;

		vf_132(&dir);
		vf_134(&pos, vec3_t(0.0f, 0.0f, -8.0f));
		cartes_2_ypr(&ypr, dir);
		pos += dir * 15.0f;
		offset = (rand() % 60 - 30.0f) * 0.1f;
		pos[0] += offset;
		offset = (rand() % 60 - 30.0f) * 0.1f;
		pos[1] += offset;
		offset = (rand() % 60 - 30.0f) * 0.1f;
		pos[2] += offset;
		float t = ypr[0];
		ypr[0] = ypr[2];
		ypr[2] = t;
		ypr[1] -= 90.0f;
		m.unify();
		m.translate(pos);
		m.rotate(ypr);
		m.scale(vec3_t(0.112f, 0.112f, 0.112f));
		spin_matrix.unify();
		spin_matrix.rotate(vec3_t(rand() % 4 * 90, 0.0f, 0.0f));
		m = spin_matrix * m;
		light_matrix = m;
		transpose_matrix(&light_matrix);
		rend_push_mult(&m, &light_matrix);
		skmod_draw(flare);
		rend_pop();
	}
}

void actor_weap_arifle_e::sub_53570()
{
	switch (loop_state) {
	case 3:
		loop_state = 4;
		loop_stop_time = now + 0.05f;
		break;
	case 4:
		if (now >= loop_stop_time) {
			loop_state = 0;
			if (attack_loop && snd_playing(attack_loop)) {
				snd_stop(attack_loop);
				if (attack_end)
					snd_play(attack_end);
			}
		}
		break;
	}
}

void actor_weap_arifle_e::pre_destroy()
{
	object_e::pre_destroy();
}
