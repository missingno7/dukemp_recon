// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_129cd8.h"
#include "game/gen/game_module_t.h"
#include "game/gen/class_138490.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/boss_porkchopper_e.h"
#include "game/gen/map_settings_e.h"
#include <stdlib.h>
#include "game/gen/monst_pigoid1_e.h"
#include "game/gen/actor_proj_bullet_e.h"
#include "game/gen/monst_pigoid2_e.h"
#include "game/gen/monst_pigoid3_e.h"

const char *classname_monst_pigoid1 = "monst_pigoid1";
const char *classname_monst_pigoid2 = "monst_pigoid2";
const char *classname_monst_pigoid3 = "monst_pigoid3";

int class_129cd8::attack_counter;
monst_anim_set_t class_129cd8::anims;

static int compare_hits(const void *a, const void *b)
{
	return (int)(((const pigoid_hit_t *)a)->dist - ((const pigoid_hit_t *)b)->dist);
}

static inline float difference(float a, float b)
{
	return a > b ? a - b : b - a;
}

class_129cd8::class_129cd8()
{
	field_bdc = 0;
	monst_type = 5;
	gravity_scale = 1.0f;
	pee_gravity.set(0.0f, -200.0f, 0.0f);
	next_drop_time = 0.0f;
	notice_time = 0.0f;
	noticed = false;
	cock_sound = 0;
	fire_sound = 0;
	flash_shader = 0;
	flash = false;
	casing = 0;
	muzzle_low = -15.0f;
	muzzle_high = 10.0f;
	muzzle_y = 10.0f;
	casing_offset.set(0.0f, 0.0f, 0.0f);
	flags.can_morph = true;
	flags.gun_light = true;
	casing_side = 0.0f;
}

class_129cd8::~class_129cd8()
{
}

void class_129cd8::init()
{
	int i;
	seat_moved = false;
	chopper = 0;
	class_12b838::init();
	sounds.voice[MSND_IDLE].set("sounds/e01/monst/pigoid_idle.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	sounds.voice[MSND_PAIN].set("sounds/e01/monst/pigoid_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e01/monst/pigoid_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	sounds.voice[MSND_NOTICE].set("sounds/e01/monst/pigoid_notice.ogg", server);
	sounds.voice[MSND_NOTICE].priority = 10000;
	sounds.voice[MSND_NOTICE].interval = 1.0f;
	cock_sound = snd_new("sounds/e01/monst/pigoid_gun-cock.ogg", 1, server);
	if (cock_sound)
		snd_distances(cock_sound, 1000.0f, 3000.0f);
	fire_sound = snd_new("sounds/e01/monst/pigoid_fire.ogg", 1, server);
	if (fire_sound)
		snd_distances(fire_sound, 1000.0f, 3000.0f);
	if (model_inst) {
		skmod_set_part_visible_by_name(model_inst, "helmet_packs", false);
		skmod_set_part_visible_by_name(model_inst, "pads_gun", false);
		skmod_set_part_visible_by_name(model_inst, "goggles_packs", false);
		skmod_set_part_visible_by_name(model_inst, "shield", false);
		if (get_classname() == classname_monst_pigoid1) {
			skmod_set_part_visible_by_name(model_inst, "shield", true);
		} else {
			skmod_set_part_visible_by_name(model_inst, "helmet_packs", true);
			skmod_set_part_visible_by_name(model_inst, "pads_gun", true);
			if (get_classname() == classname_monst_pigoid3)
				skmod_set_part_visible_by_name(model_inst, "goggles_packs", true);
		}
	}
	attach_model("Bip01 L Finger0", "weapon", "models/e01/monst/pigoid_hhammer.grn", "models/e01/monst/pigoid_hhammer.shd");
	set_alpha(1.0f);
	int count = vf_206()->id_count;
	for (i = 0; i < count; i++) {
		anim_desc_t *desc = vf_206()->get_anim(i, 0);
		bool has_special = desc && desc->special[0];
		if (has_special && stricmp(desc->special, "attack_group") == 0)
			desc->speed *= attack_speed;
	}
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		gravity_scale = settings->gravity_scale * 0.01f;
	pee_gravity *= gravity_scale;
	pee.coll_matcher.reset_rules(false);
	pee.stop_matcher.reset_rules(false);
	pee.stop_matcher.deny_superset(0x100, 0x10000, false);
	pee.stop_matcher.deny_superset(0x100, 0x20000, false);
	pee.stop_matcher.accept_superset(0x100, 0, true);
	pee.set_shader("shaders/particles/pee.shd");
	pee.alloc(80, 0);
	pee.gravity = pee_gravity;
	idle_delay = 0.0f;
	field_bb4 = 0.0f;
	melee_hit_delay = 0.6f;
	melee_sound_delay = 0.6f;
	flags.punch_flash = true;
	punch_flash_pos.set(0.0f, 0.0f, 70.0f);
	flash_shader = mm_precache("shaders/effects/pigcop_weapon_flash.shd");
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
	flash_colors[0] = 0;
	flash_colors[1] = 0;
	flash_colors[2] = 0;
	flash_colors[3] = 0;
	flash_colors[4] = 0;
	flash_colors[5] = 0;
	flash_vertices[0].set(0.0f, 15.0f, -15.0f);
	flash_vertices[1].set(0.0f, 15.0f, 15.0f);
	flash_vertices[2].set(0.0f, -15.0f, -15.0f);
	flash_vertices[3].set(0.0f, 15.0f, 15.0f);
	flash_vertices[4].set(0.0f, -15.0f, 15.0f);
	flash_vertices[5].set(0.0f, -15.0f, -15.0f);
	flash_position_high.set(-13.0f, 8.0f, 46.0f);
	flash_position_low.set(-13.0f, -15.0f, 38.0f);
	muzzle_low *= scale;
	muzzle_high *= get_scale();
	casing = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	casing->set_name("casingdebris");
	casing->set_value("auto_reset", "true");
	casing->set_value("number_of_uses", "0");
	casing->set_value("type", "3");
	casing->set_value("start_active", "false");
	casing->sub_65780("force_multiplier", 1.0f);
	casing->sub_65780("amount_min", 1.0f);
	casing->sub_65780("amount_max", 1.0f);
	casing->sub_65780("scale_min", 1.0f);
	casing->sub_65780("scale_max", 1.0f);
	casing->sub_65780("flare_deg", 0.0f);
	casing->particles.sprite_width = 0.2f;
	casing->particles.sprite_height = 0.1f;
	casing->sub_66250("shaders/particles/pigoid_shell_casing.shd");
	casing->sub_66270("sounds/e01/other/sg_shell.ogg");
	casing->init();
	casing_offset.set(-20.0f, 23.0f, 6.0f);
	casing_side = 0.0f;
	riding = false;
	jumped = false;
	from_chopper = false;
	landed = false;
	srv_kill(server, srv_spawn_script(server, "scripts/pwrup/sbullet.sc", 0));
}

void class_129cd8::destroy()
{
	pee.release();
	if (fire_sound) {
		snd_delete(fire_sound);
		fire_sound = 0;
	}
	if (cock_sound) {
		snd_delete(cock_sound);
		cock_sound = 0;
	}
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	class_12b838::destroy();
}

void class_129cd8::vf_147()
{
	class_12b838::vf_147();
	if (!flags.alert)
		attacks.select(++attack_counter & 3);
	if (anim == 1 && (rand() & 0x1ffff) == 1)
		state = 4;
}

void class_129cd8::vf_148()
{
	class_12b838::vf_148();
}

void class_129cd8::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	float delta = (float)get_tdelta();
	if (notice_time > 0.0f) {
		noticed = true;
		notice_time -= delta;
	} else {
		noticed = false;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (flash == true)
		sub_25bc0();
	if (attacks.kneel)
		casing_offset = casing_offset_low;
	else
		casing_offset = casing_offset_high;
	if (flags.dead == true)
		return;
	if (anim == 9) {
		pee.origin = get_world_pos();
		pee.radius_squared = 100.0f;
		pee.update(server);
		float start = skmod_get_anim_parm(model_inst, anim_handle, 0);
		float now = skmod_get_time();
		if ((now > start + 4.6 && now < start + 7.6) || (now > start + 7.7 && now < start + 7.8) || (now > start + 7.9 && now < start + 8.0)) {
			vf_215(now);
		} else if (now > start + 8.1 && now < start + 8.2) {
			vf_215(now);
		}
	}
	if (!from_chopper && health > 0.0f && spawnscript_count <= 0) {
		set_value_size("spawnscript", 1);
		set_value("spawnscript", 0, "scripts/pwrup/sbullet.sc");
	}
	if (landed && player && !vf_160(player)) {
		landed = false;
		vf_144();
		mass.stop_imatcher.reset_rules(false);
	}
}

void class_129cd8::vf_149()
{
	switch (anim) {
	case 0:
		next_anim = 1;
		return;
	case 53:
		next_anim = 54;
		seat_moved = true;
		return;
	case 54:
		if (on_ground || jumped) {
			mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1], 0.0f);
			set_transforms_dirty();
			field_b1c = false;
			next_anim = 55;
		} else {
			seat_moved = true;
		}
		return;
	case 55:
		mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1], 0.0f);
		set_transforms_dirty();
		field_b1c = false;
		next_anim = 16;
		return;
	}
	if (!flags.dead)
		next_anim = 6;
	if (riding && on_ground == true && anim != 0 && anim != 1) {
		riding = false;
		jumped = false;
		field_b1c = true;
		if (field_b20)
			field_b20->vf_116(this);
		sub_2ea30(2000.0f, true);
		state = 6;
		landed = true;
	}
	class_12b838::vf_149();
}

void class_129cd8::vf_152()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (flags.sees_player) {
		notice_time = 3.0f;
		noticed = true;
	}
	vec3_t target = player->get_world_pos();
	vec3_t here = get_world_pos();
	float dist = (target[0] - here[0]) * (target[0] - here[0]) + (target[2] - here[2]) * (target[2] - here[2]);
	if (anim >= 24 && anim <= 40) {
		sub_24920();
		return;
	}
	if (dist < ranged_dist * ranged_dist && dist > melee_dist * melee_dist) {
		if (now > next_attack_time)
			state = 14;
		else
			state = 3;
		sub_24920();
		return;
	}
	if (dist <= melee_dist * melee_dist) {
		if (now > next_attack_time)
			state = 15;
		else
			state = 3;
		return;
	}
	if (vf_181(&destination))
		vf_182(get_world_pos() + direction * 50.0f);
	state = 6;
}

void class_129cd8::vf_151()
{
	class_12b838::vf_151();
}

void class_129cd8::sub_24920()
{
	switch (anim) {
	case 5:
	case 6:
		if (sub_25520() == true) {
			if (attacks.kneel == true)
				next_anim = 35;
			else
				next_anim = 24;
		} else {
			attacks.next();
		}
		break;
	case 24:
		next_anim = 25;
		break;
	case 25:
		next_anim = 26;
		break;
	case 26:
	case 37:
		if ((float)server->loc_time > field_bb8) {
			if (!sub_25520() && !(rand() & 1)) {
				next_anim = 29;
				attacks.next();
				state = 3;
			} else if (anim == 26) {
				if (attacks.burst == true)
					next_anim = 28;
				else
					next_anim = 27;
			} else if (anim == 37) {
				if (attacks.burst == true)
					next_anim = 39;
				else
					next_anim = 38;
			}
		}
		break;
	case 27:
	case 28:
		if (attacks.again == true)
			next_anim = 26;
		else
			next_anim = 29;
		break;
	case 11:
		if (sub_25520() == true)
			next_anim = 35;
		else
			attacks.next();
		break;
	case 10:
	case 35:
		next_anim = 36;
		break;
	case 36:
		next_anim = 37;
		break;
	case 38:
	case 39:
		if (attacks.again == true)
			next_anim = 37;
		else
			next_anim = 40;
		break;
	default:
		if (!vf_158(player->mass.r_position)) {
			flags.want_turn = true;
		} else if (flags.sees_player && sub_25520() == true && !vf_156() && !vf_157()) {
			vec3_t target = player->get_world_pos();
			vec3_t here = get_world_pos();
			float z = target[2] - here[2], x = target[0] - here[0];
			if (x * x + z * z <= melee_dist * melee_dist) {
				state = 15;
			} else {
				if (attacks.kneel == true)
					next_anim = 35;
				else
					next_anim = 24;
			}
		} else {
			next_anim = 6;
		}
		break;
	}
}

void class_129cd8::vf_168()
{
	if (state != 4) {
		class_12b838::vf_168();
	} else {
		next_anim = 9;
	}
}

void class_129cd8::vf_175()
{
	if (state == 15) {
		if (anim == 26) {
			next_anim = 1;
		} else {
			next_anim = 33;
		}
	}
}

void class_129cd8::vf_170()
{
	if (anim && state != 1) {
		if (state == 2) {
			next_anim = state;
		}
	} else {
		next_anim = 1;
	}
}

void class_129cd8::vf_179()
{
	if (anim >= 0 && anim <= 1) {
		next_anim = 53;
	}
}

void class_129cd8::vf_216()
{
	float delay;
	switch (anim) {
	case 10:
		delay = 0.4f;
		break;
	case 35:
		delay = 0.2f;
		break;
	default:
		delay = 0.5f;
		break;
	}
	if (attack_speed > 0.0f)
		delay /= attack_speed;
	else
		delay = 0.0f;
	sub_33d50(delay, 3, 0);
}

void class_129cd8::touch(colldesc_t *desc)
{
	class_12b838::touch(desc);
	if (riding) {
		class_137378 *other = (class_137378 *)desc->entity;
		if (other && (other->type & 2) && ((other->type_user & 0x20) || (other->type_user & 0x100))) {
			vec3_t direction;
			if (other->mass.r_position[0] == mass.r_position[0] && other->mass.r_position[2] == mass.r_position[2]) {
				ypr_2_cartes(&direction, other->mass.c_rotation);
			} else {
				vec3_t pos = mass.r_position;
				other->field_b20->vf_123(&pos);
				direction = pos - other->mass.r_position;
			}
			direction[1] += 50.0f;
			direction[0] += direction[0] < 0.0f ? -60.0f : 60.0f;
			vec3_normalize_fast(&direction, direction);
			if (other->field_b20) {
				class_137378 probe;
				cartes_2_ypr(&probe.mass.c_rotation, direction);
				probe.mass.r_position = mass.r_position;
				other->field_b20->vf_116(&probe);
				ypr_2_cartes(&direction, probe.mass.c_rotation);
			}
			sub_2f1b0(direction, 400);
			jumped = true;
		}
	}
}

void class_129cd8::physics()
{
	if (state == 19) {
		object_e::physics();
		switch (anim) {
		case 53:
			break;
		case 54:
			if (mass.physics && !mass.steady && !gravity_disabled && !on_ground) {
				vec3_t force;
				game_module->sub_e7e00(this, &force);
				force *= 0.5f;
				force_insert(force, server->loc_tdelta);
			}
			break;
		default:
			apply_gravity();
			break;
		}
	} else {
		class_137378::physics();
	}
}

void class_129cd8::vf_199(int anim)
{
	monst_event_t data;
	switch (anim) {
	case 24:
	case 35:
		vf_216();
		break;
	case 10:
		vf_216();
		if (!(server->flags & 8))
			set_height_scale(0.6f);
		break;
	case 26:
	case 37:
		field_bb8 = (float)server->loc_time + field_bb4;
		break;
	case 27:
	case 28:
		data.flag = true;
		muzzle_y = muzzle_high;
		sub_33d50(0.1f, 4, &data);
		break;
	case 38:
	case 39:
		muzzle_y = muzzle_low;
		data.flag = false;
		sub_33d50(0.1f, 4, &data);
		break;
	default:
		class_12b838::vf_199(anim);
		break;
	}
}

bool class_129cd8::vf_195()
{
	monst_event_t data;
	data.position[0] = 1.0f;
	sub_33d50(0.2f, 8, &data);
	return true;
}

bool class_129cd8::vf_196()
{
	monst_event_t data;
	data.position[0] = 0.6f;
	sub_33d50(0.5f, 8, &data);
	return true;
}

bool class_129cd8::vf_180()
{
	switch (anim) {
	case 10:
	case 35:
	case 37:
	case 38:
	case 39:
	case 40:
		return false;
	}
	return class_12b838::vf_180();
}

void class_129cd8::store_user_state(void *file)
{
	int version = 1;
	double now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	float t = now;
	time = next_drop_time - t;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &attacks.shots, sizeof(attacks.shots));
	vfs_write(file, &attacks.burst, sizeof(attacks.burst));
	vfs_write(file, &attacks.kneel, sizeof(attacks.kneel));
	vfs_write(file, &attacks.again, sizeof(attacks.again));
	vfs_write(file, &attacks.count, sizeof(attacks.count));
	vfs_write(file, &attacks.current, sizeof(attacks.current));
	vfs_write(file, &muzzle_y, sizeof(muzzle_y));
	vfs_write(file, &notice_time, sizeof(notice_time));
	vfs_write(file, &noticed, sizeof(noticed));
	class_12b838::store_user_state(file);
}

void class_129cd8::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &next_drop_time, sizeof(next_drop_time));
	vfs_read(file, &attacks.shots, sizeof(attacks.shots));
	vfs_read(file, &attacks.burst, sizeof(attacks.burst));
	vfs_read(file, &attacks.kneel, sizeof(attacks.kneel));
	vfs_read(file, &attacks.again, sizeof(attacks.again));
	vfs_read(file, &attacks.count, sizeof(attacks.count));
	vfs_read(file, &attacks.current, sizeof(attacks.current));
	vfs_read(file, &muzzle_y, sizeof(muzzle_y));
	vfs_read(file, &notice_time, sizeof(notice_time));
	vfs_read(file, &noticed, sizeof(noticed));
	class_12b838::restore_user_state(file);
}

void class_129cd8::vf_205()
{
	next_drop_time += (float)server->loc_time;
	class_12b838::vf_205();
}

bool class_129cd8::sub_25520()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	vec3_t from = get_world_pos();
	if (attacks.kneel == true)
		from[1] += muzzle_low;
	else
		from[1] += muzzle_high;
	vec3_t to = from + direction * 1000.0f;
	tmatcher_t stop, coll;
	stop.reset_rules(false);
	stop.deny_superset(0x100, 0x10000, false);
	stop.deny_superset(0x100, 0x20000, false);
	stop.accept_superset(0x100, 0, true);
	coll.deny_superset(2, 0x40, false);
	stop.deny_ptr(this);
	coll.reset_rules(false);
	coll.deny_superset(2, 0x40, false);
	coll.accept_superset(2, 0, true);
	coll.deny_ptr(this);
	vec3_t hit;
	phys_ray_collide(server, from, to, &hit, &stop, &coll);
	const colldesc_t *desc = 0;
	entity_t *entity = 0;
	const vdatalist_t *list = phys_collide_history(server);
	const vdatalist_t::node_t *pos = list->get_first();
	if (pos) {
		desc = (const colldesc_t *)vdatalist_t::get_data(pos);
		if (desc)
			entity = desc->entity;
	}
	int last = 0;
	float limit = 0.0f;
	hit_count = 0;
	while (entity) {
		float dist = (desc->local_pos - from).length_squared();
		if (hit_count < 3) {
			hits[hit_count].desc = desc;
			hits[hit_count].entity = entity;
			hits[hit_count].dist = dist;
			if (hit_count == 0) {
				limit = dist;
			} else if (dist < limit) {
				last = hit_count;
				limit = dist;
			}
			hit_count++;
		} else if (dist < limit) {
			hits[last].desc = desc;
			hits[last].entity = entity;
			hits[last].dist = dist;
			limit = dist;
		}
		pos = list->get_next(pos);
		if (!pos)
			break;
		desc = (const colldesc_t *)vdatalist_t::get_data(pos);
		if (!desc)
			break;
		entity = desc->entity;
	}
	if (hit_count >= 2)
		qsort(hits, hit_count, sizeof(pigoid_hit_t), compare_hits);
	if (hit_count >= 1 && (hits[0].entity->type & 2) && (hits[0].entity->type_user & 0x20))
		return false;
	return true;
}

void class_129cd8::vf_190(const monst_alert_t *alert)
{
	class_12b838::vf_190(alert);
}

bool class_129cd8::vf_214()
{
	if (anim == 0)
		return true;
	if (anim == 1)
		return true;
	if (anim == 9)
		return true;
	if (anim == 13)
		return true;
	bool last = anim == 15;
	return last;
}

void class_129cd8::vf_215(float now)
{
	float time = server->loc_time;
	if (time < next_drop_time)
		return;
	next_drop_time = time + 0.1f;
	vec3_t pos;
	pos = mass.r_position;
	pos[1] -= 4.0f;
	vec3_t velocity;
	ypr_2_cartes(&velocity, mass.c_rotation);
	velocity = velocity.rotate_delta(vec3_t(0.0f, -90.0f, 0.0f));
	velocity.normalize();
	velocity *= 100.0f;
	float middle = (float)skmod_get_anim_parm(model_inst, anim_handle, 0) + 6.1f;
	float force = 1.5f - difference(middle, now);
	if (force < 0.0f)
		force = 0.0f;
	if (force > 0.75)
		force = 0.75f;
	velocity *= force;
	psys_particle_t *p = pee.add_particle();
	if (p) {
		p->pos = pos;
		p->velocity = velocity;
		p->life = 2.0f;
		p->size = (rand() % 500) * 0.001f + 1.0f;
		p->shrink = 0.0f;
		p->gravity = true;
		p->additive = 0;
		p->alpha = 1.0f;
		p->collision = 4;
		p->ground_state = 1;
		p->is_trail = 0;
		p->fade = 1.0f / p->life;
	}
}

void class_129cd8::pre_draw()
{
	class_137378::pre_draw();
	if (chopper && seat_moved) {
		chopper->update_transforms();
		sub_26120();
		seat_moved = false;
	}
}

void class_129cd8::draw(const vec3_t &camera)
{
	class_12b838::draw(camera);
	if (anim == 9)
		pee.draw(camera, true);
	if (flash == true)
		sub_25c40();
}

void class_129cd8::sub_25bc0()
{
	flash_alpha -= (float)server->loc_tdelta * flash_rate;
	if (flash_alpha < 0.0f) {
		flash = false;
		return;
	}
	int i = (int)(flash_alpha * 255.0f);
	unsigned long color = 0xff << 24 | i << 8 | i;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
}

void class_129cd8::sub_25c40()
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

void class_129cd8::vf_207(int event, const monst_event_t *data)
{
	if (flags.dead == true)
		return;
	switch (event) {
	case 3:
		if (cock_sound) {
			snd_position(cock_sound, get_world_pos());
			snd_play(cock_sound);
		}
		break;
	case 4:
		if (data->flag == true) {
			muzzle_y = muzzle_high;
			flash_position = flash_position_high;
		} else {
			muzzle_y = muzzle_low;
			flash_position = flash_position_low;
		}
		flash = true;
		flash_alpha = 1.0f;
		flash_rate = 5.0f;
		vf_186();
		break;
	default:
		class_12b838::vf_207(event, data);
		break;
	}
}

void class_129cd8::vf_217()
{
	if (casing) {
		vec3_t side;
		vf_135(&side);
		casing->activate.send(sid, uid, 1);
		casing->mass.r_position = mass.r_position + casing_offset;
		casing->mass.r_position += side * casing_side;
		vec3_t rotation(0.0f, 0.0f, 1.0f);
		vec3_t back = side * -1.0f;
		vec3_t turn(60.0f, -((rand() & 3) + 15.0f), 0.0f);
		rotation.rotate(turn);
		cartes_2_ypr(&turn, back);
		rotation.rotate(turn);
		cartes_2_ypr(&casing->mass.c_rotation, rotation);
		casing->field_c20 = 0.0f;
	}
}

void class_129cd8::sub_25ff0(boss_porkchopper_e *new_chopper)
{
	chopper = new_chopper;
	new_chopper->riders.append(this);
	gravity_disabled = false;
	always_awake = true;
	have_pre_draw = true;
	riding = true;
	from_chopper = true;
	flags.bit_30 = true;
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.accept_superset(0x100, 0, true);
	mass.stop_matcher.accept_superset(2, 0x20, true);
	mass.stop_matcher.deny_ptr(this);
	mass.coll_matcher.reset_rules(false);
	mass.coll_matcher.accept_superset(0x100, 0, true);
	mass.coll_matcher.accept_superset(2, 0x20, true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.accept_superset(2, 0x100, true);
	mass.stop_imatcher.accept_superset(2, 0x100, true);
	if (new_chopper->player)
		field_b20 = new_chopper->player->field_b20;
	else
		field_b20 = 0;
	state = 19;
	next_anim = 53;
	vf_200();
	sub_26120();
}

void class_129cd8::sub_26120()
{
	field_b1c = false;
	if (chopper) {
		bool first = true;
		float best = 999999.0f;
		matrix_t seat;
		vec3_t v;
		vec3_t pos = get_world_pos();
		chopper->mass.axial.inverse.mult_point(&pos);
		for (int i = 0; i < chopper->seat_count; i++) {
			matrix_t m;
			chopper->get_seat(i, &v, &m);
			if (first == true || pos.dist_squared(v) < best) {
				seat = m;
				first = false;
				best = pos.dist_squared(v);
			}
		}
		if (first == true)
			return;
		if (anim != 54) {
			v.set(6.0f, -34.0f, 41.0f);
			seat.mult_point(&v);
			chopper->mass.axial.matrix.mult_point(&v);
			mass.r_position = v;
			mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1] - 90.0f, 0.0f);
		} else {
			v.set(6.0f, 28.0f, 0.0f);
			seat.mult_point(&v);
			chopper->mass.axial.matrix.mult_point(&v);
			vec3_t to = get_world_pos();
			to[0] = v[0];
			to[2] = v[2];
			mass.r_position = to;
			mass.c_rotation.set(0.0f, chopper->mass.c_rotation[1] - 90.0f, 0.0f);
		}
		set_transforms_dirty();
	}
}

void class_129cd8::vf_192(bool gib, bool in_front, int chance, int type)
{
	if (chopper && !flags.dead) {
		chopper->rider_count--;
		game_module->sub_e7f30(chopper->rider_count);
	}
	class_12b838::vf_192(gib, in_front, chance, type);
}

void class_129cd8::vf_193()
{
	if (chopper) {
		vptrlist_t *riders = &chopper->riders;
		riders->remove_pos(riders->find_ptr(this, 0));
		if (chopper->field_15b4 == this)
			chopper->field_15b4 = 0;
		chopper = 0;
	}
	class_12b838::vf_193();
}

void class_129cd8::vf_154()
{
	class_12b838::vf_154();
}

void monst_pigoid1_e::init()
{
	class_129cd8::init();
	attacks.count = 6;
	attacks.list[0].kneel = false;
	attacks.list[1].kneel = false;
	attacks.list[2].kneel = false;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = false;
	attacks.list[5].kneel = false;
	casing_offset_high.set(-23.0f, 5.0f, -10.0f);
	casing_offset_low.set(-16.0f, -15.0f, -10.0f);
}

void monst_pigoid1_e::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->vf_131("clip_to_frustrum", 0.0f);
		bullet->sub_39000(this, 10.0f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	vf_217();
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
}

void monst_pigoid2_e::init()
{
	class_129cd8::init();
	attacks.count = 6;
	attacks.list[0].kneel = true;
	attacks.list[1].kneel = false;
	attacks.list[2].kneel = true;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = true;
	attacks.list[5].kneel = true;
	attacks.list[6].kneel = false;
	attacks.list[7].kneel = false;
	casing_offset_high.set(-25.76f, 5.6f, -11.2f);
	casing_offset_low.set(-17.92f, -16.8f, -11.2f);
	flash_vertices[0].set(0.0f, 18.0f, -18.0f);
	flash_vertices[1].set(0.0f, 18.0f, 18.0f);
	flash_vertices[2].set(0.0f, -18.0f, -18.0f);
	flash_vertices[3].set(0.0f, 18.0f, 18.0f);
	flash_vertices[4].set(0.0f, -18.0f, 18.0f);
	flash_vertices[5].set(0.0f, -18.0f, -18.0f);
	flash_position_high[2] = 53.0f;
	flash_position_low[2] = 43.0f;
}

void monst_pigoid2_e::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->vf_131("clip_to_frustrum", 0.0f);
		bullet->sub_39000(this, 10.0f, true, false);
		bullet->decal_count = 4;
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	vf_217();
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
}

void monst_pigoid3_e::init()
{
	class_129cd8::init();
	attacks.count = 9;
	attacks.list[0].kneel = false;
	attacks.list[1].kneel = true;
	attacks.list[2].kneel = false;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = false;
	attacks.list[5].kneel = true;
	attacks.list[6].kneel = false;
	attacks.list[7].kneel = true;
	attacks.list[8].kneel = false;
	attacks.list[0].shots = 3;
	attacks.list[1].shots = 3;
	attacks.list[2].shots = 6;
	attacks.list[3].shots = 3;
	attacks.list[4].shots = 3;
	attacks.list[5].shots = 3;
	attacks.list[6].shots = 6;
	attacks.list[7].shots = 3;
	attacks.list[8].shots = 3;
	casing_offset_high.set(-28.75f, 6.25f, -12.5f);
	casing_offset_low.set(-20.0f, -18.75f, -12.5f);
	flash_vertices[0].set(0.0f, 23.0f, -23.0f);
	flash_vertices[1].set(0.0f, 23.0f, 23.0f);
	flash_vertices[2].set(0.0f, -23.0f, -23.0f);
	flash_vertices[3].set(0.0f, 23.0f, 23.0f);
	flash_vertices[4].set(0.0f, -23.0f, 23.0f);
	flash_vertices[5].set(0.0f, -23.0f, -23.0f);
	flash_position_high[2] = 80.0f;
	flash_position_low[2] = 62.0f;
}

void monst_pigoid3_e::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->vf_131("clip_to_frustrum", 0.0f);
		bullet->sub_39000(this, 10.0f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	vf_217();
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
}
