// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_anims.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_prpg_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#pragma hdrstop
#include "game/gen/actor_weap_prpg_e.h"

static weapon_anim_set_t weapon_anims;
const char *classname_actor_weap_prpg = "actor_weap_prpg";

actor_weap_prpg_e::actor_weap_prpg_e()
{
	fired = false;
	used_puffs = 0;
	active_puffs = 0;
	free_puffs = 0;
	active_count = 0;
	smoke_shader = 0;
	attack_anim = 0;
	up_attack_anim = 1;
	ladder_left_attack_anim = 2;
	ladder_left_idle_anim = 3;
	ladder_right_attack_anim = 4;
	ladder_right_idle_anim = 5;
	ladder_back_attack_anim = 6;
	ladder_back_idle_anim = 7;
	swing_attack_anim = 8;
	crouch_attack_anim = 9;
	idle_kind = -1;
	loaded = true;
	dryfire = 0;
	proj_damage = 20.0f;
}

actor_weap_prpg_e::~actor_weap_prpg_e()
{
}

void actor_weap_prpg_e::destroy()
{
	class_131108::destroy();
	weapon_anims.release();
	if (dryfire)
		snd_delete(dryfire);
	dryfire = 0;
	if (smoke_shader)
		ci_dec_refs(smoke_shader);
	smoke_shader = 0;
	fire_sounds.release();
}

void actor_weap_prpg_e::vf_140(const char *key, def_obj_t *def)
{
	class_131108::vf_140(key, def);
	if (strcmp("idle_delay", key) == 0) {
		idle_delay = def->get_real(key, -1);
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
	} else if (stricmp("proj_damage", key) == 0) {
		proj_damage = def->get_real(key, -1);
	}
}

void actor_weap_prpg_e::init()
{
	class_131108::init();
	weapon_anims.add_ref();
	vf_144(&weapon_anims, "prpg_anims");
	sub_51110("prpg_desc");
	if (snd_new)
		dryfire = snd_new("sounds/e04/weap/pr_dryfire.ogg", 0, (entity_proc_t *)-1);
	smoke_shader = mm_precache("shaders/particles/smoke_01.shd");
	fire_sounds.count = 3;
	fire_sounds.load("sounds/e04/weap/pr_fire.ogg");
	srv_kill(server, game_module->sub_e90e0(server, "scripts/proj/proj_prpg.sc", "proj_prpg"));
}

void actor_weap_prpg_e::c_handler()
{
	class_131108::c_handler();
	sub_587f0();
	sub_550a0();
	run_ladder();
	launch();
	if (state == 6) {
		draw_enabled = true;
	}
	run_puffs();
}

// Every weapon has its own copy; the linker folded them to one (0x587f0).
void actor_weap_prpg_e::sub_587f0()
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

// Every weapon has its own copy; the linker folded them to one (0x550a0).
void actor_weap_prpg_e::sub_550a0()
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

void actor_weap_prpg_e::pre_draw()
{
	entity_t::pre_draw();
	run_attack();
}

void actor_weap_prpg_e::run_ladder()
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

void actor_weap_prpg_e::run_attack()
{
	float idle_time = now - last_shot;

	if ((state == WPS_IDLE || idle_time > 0.5f) && command & WPF_FIRE) {
		int variant = attack_anim;
		if (pose.ladder == true) {
			if (pose.ladder_back == true)
				variant = ladder_back_attack_anim;
			else if (pose.ladder_left == true)
				variant = ladder_left_attack_anim;
			else
				variant = ladder_right_attack_anim;
		} else if (pose.swinging == true) {
			variant = swing_attack_anim;
		} else if (pose.up == true) {
			variant = up_attack_anim;
		} else if (pose.crouched == true) {
			variant = crouch_attack_anim;
		}
		if (vf_135(WPS_ATTACKING, variant)) {
			status |= WPF_FIRE;
			state = WPS_ATTACKING;
			if (owner) {
				if (owner->type & 2 && owner->type_user & 0x10 && !((class_137378 *)owner)->vf_137(weapon_ammo[weapon], 1)) {
					if (dryfire && !snd_playing(dryfire))
						snd_play(dryfire);
					game_module->sub_e89a0(0.0f, 2000.0f, 0.05f);
					vf_129();
					return;
				}
				draw_enabled = true;
				sub_50f50(0.2f, 0);
				last_shot = now;
				loaded = false;
				fired = true;
				vec3_t angles;
				vf_132(&angles);
				cartes_2_ypr(&angles, angles);
				vec3_t turn(0.0f, 0.0f, 0.0f);
				vec3_t dir(0.0f, 0.0f, 1.0f);
				dir.rotate(turn);
				dir.rotate(angles);
				start_puff(dir);
				turn.set(0.0f, 180.0f, 0.0f);
				dir.set(0.0f, 0.0f, 1.0f);
				dir.rotate(turn);
				dir.rotate(angles);
				start_puff(dir);
				snd_element_t *sound = fire_sounds.sounds[fire_sounds.current];
				if (++fire_sounds.current >= fire_sounds.count)
					fire_sounds.current = 0;
				if (sound)
					snd_play(sound);
			}
		}
	} else if (state == WPS_ATTACKING && anim_done == true) {
		if (!(idle_time > idle_delay) && command & WPF_DRAWN) {
			vf_138();
		} else {
			if (!pose.ladder)
				vf_139(0.1f, true);
			state = WPS_IDLE;
			status &= ~WPF_FIRE;
		}
	}
}

void actor_weap_prpg_e::launch()
{
	if (fired && loaded) {
		fired = false;
		vec3_t offset(0.0f, 0.0f, 10.0f);
		vec3_t dir, pos;
		actor_proj_prpg_e *rocket = (actor_proj_prpg_e *)srv_spawn_script(server, "scripts/proj/proj_prpg.sc", "proj_prpg");
		if (rocket) {
			vf_132(&dir);
			vf_133(&pos, offset);
			if (owner && owner->type & 2 && owner->type_user & 0x100) {
				vec3_t recoil;
				((actor_player_e *)owner)->sub_7efc0(&recoil);
				game_module->sub_e89a0(recoil[0] * 10000.0f, recoil[1] * 10000.0f, 0.05f);
			}
			if (rocket->type & 2 && rocket->type_user & 0x400) {
				if (game_module->state->stats.power[2] > 0.0f)
					rocket->damage = proj_damage * power_scale;
				else
					rocket->damage = proj_damage;
				rocket->launch_position = pos;
				rocket->mass.r_position = pos;
				rocket->mass.position_velocity += dir * 800.0f;
				rocket->sub_39000((entity_t *)owner, 0.2f, true, false);
				rocket->sub_39980(sub_510f0());
			}
		}
	}
}

void actor_weap_prpg_e::vf_133(vec3_t *out, const vec3_t &offset)
{
	if (model_inst) {
		int bone = skmod_get_bone_index(model_inst, "weapon");
		if (bone == -1) {
			class_131108::vf_133(out, offset);
			return;
		}
		matrix_t m;
		out->set(0.0f, 0.0f, 0.0f);
		skmod_get_bone_transform(model_inst, bone, &m);
		m.mult_point(out);
		*out += offset;
		mass.axial.matrix.mult_point(out);
		if (owner && owner->type & 2 && owner->type_user & 0x100) {
			tmatcher_t matcher;
			matcher.reset_rules(true);
			matcher.deny_superset(2, 0x1000, false);
			matcher.deny_superset(2, 0x400, false);
			matcher.deny_superset(2, 0x800, false);
			matcher.deny_superset(0x200000, 0x400, false);
			matcher.deny_superset(0x100, 0x10000, false);
			matcher.deny_superset(0x100, 0x20000, false);
			matcher.deny_superset(2, 0x80, false);
			matcher.deny_superset(2, 0x20000000, false);
			matcher.deny_superset(2, 0x100, false);
			colldesc_t *hit = phys_ray_test(server, ((object_e *)owner)->get_world_pos(), *out, &matcher, &matcher);
			if (hit)
				*out = hit->local_pos;
		}
	}
}

void actor_weap_prpg_e::vf_131(int event)
{
	if (!event) {
		loaded = true;
	}
}

void actor_weap_prpg_e::vf_128()
{
	precache_sound("sounds/e01/explo/pipe-explode.ogg", 0);
}

void actor_weap_prpg_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	draw_puffs();
}

void actor_weap_prpg_e::draw_puffs()
{
	vec3_t center(0.0f, 0.0f, 0.0f);

	if (smoke_shader) {
		int count = 0;
		for (sprite_t *puff = active_puffs; puff; puff = puff->next_sprite)
			sprites[count++] = puff;
		if (count) {
			count--;
			for (int i = 0; i < count; i++) {
				sprites[i]->next_sprite = sprites[i + 1];
				center += sprites[i]->pos;
			}
			count++;
			center /= (float)count;
			rend_push();
			rend_identity();
			rend_sprite(smoke_shader, center, 255.0f, count, sprites[0], 0.2f, 0.2f, true, -1.0f);
			rend_pop();
		}
	}
}

prpg_puff_t *actor_weap_prpg_e::new_puff()
{
	prpg_puff_t *puff;

	if (free_puffs) {
		puff = free_puffs;
		free_puffs = (prpg_puff_t *)puff->next_sprite;
	} else {
		if (used_puffs >= 150)
			return 0;
		puff = &puffs[used_puffs++];
	}
	if (puff) {
		puff->next_sprite = active_puffs;
		active_puffs = puff;
		active_count++;
		return puff;
	}
	return 0;
}

void actor_weap_prpg_e::delete_puff(prpg_puff_t *puff)
{
	if (puff) {
		if (puff == active_puffs)
			active_puffs = (prpg_puff_t *)puff->next_sprite;
		puff->next_sprite = free_puffs;
		free_puffs = puff;
		active_count--;
	}
}

void actor_weap_prpg_e::start_puff(const vec3_t &dir)
{
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t offset(0.0f, 0.0f, 0.0f);

	vf_133(&pos, offset);
	prpg_puff_t *puff = new_puff();
	if (puff) {
		puff->velocity = dir * 200.0f;
		puff->pos = pos;
		puff->life = 0.5f;
		puff->size = 1.0f;
		puff->shrink_speed = -1.0f;
		puff->gray = 0;
		puff->alpha = 1.0f;
		puff->fade_speed = 2.0f;
		puff->spin_speed = 0.0f;
		puff->trail_time = 0.05f;
		puff->trail_pos = pos;
		puff->kind = 0;
	}
}

void actor_weap_prpg_e::add_trail(prpg_puff_t *puff)
{
	vec3_t end = puff->pos;
	vec3_t step = end - puff->trail_pos;
	float length = step.length();
	vec3_t pos = puff->trail_pos;
	int count = 1 - (int)(length * -0.1f);
	float step_length = length / count;

	step.normalize();
	step *= step_length;
	puff->trail_pos = end;
	for (int i = 0; i < count; i++) {
		prpg_puff_t *p = new_puff();
		if (!p)
			break;
		p->velocity.set(0.0f, (float)(rand() % 60), 0.0f);
		p->pos = pos;
		p->life = 1.0f;
		p->size = 1.0f;
		p->shrink_speed = -0.5f;
		p->gray = 0;
		p->alpha = 1.0f;
		p->fade_speed = 1.0f;
		p->spin_speed = 0.0f;
		p->kind = 1;
		pos += step;
	}
}

void actor_weap_prpg_e::run_puffs()
{
	float frame_time = server->loc_tdelta;
	prpg_puff_t *last = 0;
	prpg_puff_t *puff = active_puffs;

	while (puff) {
		puff->life -= frame_time;
		if (puff->life <= 0.0f) {
			prpg_puff_t *next = (prpg_puff_t *)puff->next_sprite;
			delete_puff(puff);
			puff = next;
			if (last)
				last->next_sprite = next;
		} else {
			if (puff->kind == 0) {
				puff->trail_time -= frame_time;
				if (puff->trail_time <= 0.0f) {
					puff->trail_time = 0.05f;
					add_trail(puff);
				}
			}
			puff->pos += puff->velocity * frame_time;
			puff->size -= frame_time * puff->shrink_speed;
			puff->rotation = (float)fmod(frame_time * puff->spin_speed + puff->rotation, 360.0);
			puff->alpha -= frame_time * puff->fade_speed;
			if (puff->alpha < 0.0f)
				puff->alpha = 0.0f;
			if (puff->alpha > 1.0f)
				puff->alpha = 1.0f;
			unsigned long color;
			if (puff->gray) {
				int c = (int)(puff->alpha * 255.0f);
				color = (255 << 24) | (c << 16) | (c << 8) | c;
			} else {
				color = ((int)(puff->alpha * 255.0f) << 24) | 0xffffff;
			}
			puff->color = color;
			last = puff;
			puff = (prpg_puff_t *)puff->next_sprite;
		}
	}
}
