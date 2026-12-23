// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/class_127ab0.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"
#include "game/gen/free_light_e.h"
#include "game/gen/monst_femech1_e.h"
#include "game/gen/monst_femech2_e.h"
#include "game/gen/monst_femech3_e.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/monst_femechB_e.h"

extern const char *classname_actor_proj_fm_bolt2;

const char *classname_monst_femech1 = "monst_femech1";
const char *classname_monst_femech2 = "monst_femech2";
const char *classname_monst_femech3 = "monst_femech3";
const char *classname_monst_femechB = "monst_femechB";

monst_anim_set_t class_127ab0::anims;

class_127ab0::class_127ab0()
{
	monst_type = 10;
	flags.can_hyper = true;
	field_bdc = 0;
	attack_sound = 0;
	notice_time = 0.0f;
	noticed = false;
	run_chance = 100;
	flash_shader = 0;
	explosion_part = 0.0f;
	step_sounds[0] = 0;
	step_sounds[1] = 0;
	melee_damage_type = 1;
}

class_127ab0::~class_127ab0()
{
}

void class_127ab0::init()
{
	int i;
	class_12b838::init();
	field_b60 = scale * 0.6f;
	if (model_inst) {
		if (get_classname() == classname_monst_femech3 || get_classname() == classname_monst_femechB) {
			skmod_set_part_visible_by_name(model_inst, "leg_internal", false);
			skmod_set_part_visible_by_name(model_inst, "femech1_hair", false);
		} else {
			skmod_set_part_visible_by_name(model_inst, "leg_internal", false);
		}
	}
	flags.explodes = true;
	sounds.voice[MSND_IDLE].set("sounds/e01/monst/femmech_ambient.ogg", server);
	sounds.voice[MSND_IDLE].set_delay(6.0f, 14.0f);
	if (rand() % 4 > 0) {
		char name[64];
		sprintf(name, "sounds/e01/voice/fm_taunt%d.ogg", rand() % 6 + 1);
		sounds.voice[MSND_NOTICE].set(name, server, 0);
		sounds.voice[MSND_NOTICE].priority = 10000;
		sounds.voice[MSND_NOTICE].interval = 1.0f;
	}
	sounds.voice[MSND_PAIN].set("sounds/e01/monst/femmech_pain.ogg", server);
	sounds.voice[MSND_PAIN].priority = 1;
	sounds.voice[MSND_PAIN].interval = 1.0f;
	sounds.voice[MSND_DEATH].set("sounds/e01/monst/femmech_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	attack_sound = snd_new("sounds/e01/monst/femmech_attack.ogg", 1, server);
	if (attack_sound)
		snd_distances(attack_sound, 1000.0f, 3000.0f);
	for (i = 0; i < 3; i++) {
		electric_finger_t *bolt = &bolts[i];
		bolt->fixed_end = true;
		bolt->width = 6.0f;
		bolt->init(20);
		bolt->ignore(this, 0.2f, true, true);
		bolt->active = false;
	}
	flash = false;
	flash_shader = mm_precache("shaders/particles/electric_finger_flash.shd");
	flash_vertices[0].set(-20.0f, 20.0f, 0.0f);
	flash_vertices[1].set(20.0f, 20.0f, 0.0f);
	flash_vertices[2].set(-20.0f, -20.0f, 0.0f);
	flash_vertices[3].set(20.0f, 20.0f, 0.0f);
	flash_vertices[4].set(20.0f, -20.0f, 0.0f);
	flash_vertices[5].set(-20.0f, -20.0f, 0.0f);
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
	sparks.coll_matcher.reset_rules(false);
	sparks.stop_matcher.reset_rules(false);
	sparks.stop_matcher.deny_superset(0x100, 0x10000, false);
	sparks.stop_matcher.deny_superset(0x100, 0x20000, false);
	sparks.stop_matcher.accept_superset(0x100, 0, true);
	sparks.set_shader("shaders/particles/spark.shd");
	sparks.alloc(30, 0);
	sparks.gravity.set(0.0f, -300.0f, 0.0f);
	step_sounds[0] = snd_new("sounds/e01/monst/femmech_walk01.ogg", 1, server);
	step_sounds[1] = snd_new("sounds/e01/monst/femmech_walk02.ogg", 1, server);
	step_time = 0.0f;
	step_count = 0;
	set_height_scale(0.71f);
}

void class_127ab0::destroy()
{
	int i;
	class_12b838::destroy();
	if (step_sounds[0]) {
		snd_delete(step_sounds[0]);
		step_sounds[0] = 0;
	}
	if (step_sounds[1]) {
		snd_delete(step_sounds[1]);
		step_sounds[1] = 0;
	}
	if (attack_sound) {
		snd_delete(attack_sound);
		attack_sound = 0;
	}
	for (i = 0; i < 3; i++)
		bolts[i].release();
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	sparks.release();
}

void class_127ab0::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	sub_1a390();
	sub_34e30();
	float delta = get_tdelta();
	if (notice_time > 0.0f) {
		noticed = true;
		notice_time -= delta;
	} else {
		noticed = false;
	}
	class_12b838::c_handler();
	if (pending_signal != SIG_term && model_inst) {
		sub_1a890();
		if (flash == true)
			sub_1a650();
		sparks.update(server);
		if (get_height_scale() > 0.71f)
			set_height_scale(0.71f);
	}
}

void class_127ab0::vf_149()
{
	class_12b838::vf_149();
	if (anim == 19) {
		if (taunt_end_time == 0.0f || (taunt_end_time != 0.0f && (float)server->loc_time > taunt_end_time)) {
			state = 6;
			taunt_end_time = 0.0f;
		}
	} else if (state != 10) {
		taunt_end_time = 0.0f;
	}
}

void class_127ab0::vf_152()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (flags.sees_player) {
		notice_time = 5.0f;
		noticed = true;
	}
	vec3_t target = player->mass.r_position;
	vec3_t here = mass.r_position;
	float dist = (target[0] - here[0]) * (target[0] - here[0]) + (target[2] - here[2]) * (target[2] - here[2]);
	if (dist <= melee_dist * melee_dist) {
		if (((anim < 24 || anim > 40) && now > next_attack_time && !player->sub_7b350()) || (anim >= 15 && anim <= 16))
			state = 15;
		else
			state = 3;
		return;
	}
	if (vf_181(&destination))
		vf_182(mass.r_position + direction * 50.0f);
	if (state != 6 && state != 10) {
		if (sub_199a0())
			state = (rand() & 0x7f) < run_chance ? 10 : 6;
		else
			state = 6;
	}
}

void class_127ab0::vf_151()
{
	if (noticed)
		class_12b838::vf_151();
	else
		class_12b838::vf_151();
}

void class_127ab0::vf_168()
{
	if (state != 10) {
		class_12b838::vf_168();
	} else {
		next_anim = 19;
	}
}

bool class_127ab0::sub_199a0()
{
	vec3_t here = get_world_pos();
	vec3_t target = player->get_world_pos();
	return (here[0] - target[0]) * (here[0] - target[0]) + (here[2] - target[2]) * (here[2] - target[2]) > melee_dist * melee_dist;
}

void class_127ab0::vf_186()
{
	vec3_t muzzle(0.0f, scale * -30.0f, scale * 115.0f);
	matrix_t m;
	m.unify();
	m.rotate(mass.c_rotation);
	m.mult_point(&muzzle);
	muzzle += get_world_pos();
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	class_12da78 *bolt = (class_12da78 *)srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (bolt) {
		bolt->init();
		bolt->damage = damage_ranged;
		bolt->mass.r_position = muzzle;
		bolt->mass.position_velocity = direction * 500.0f;
		bolt->sub_39000(this, 0.5f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)server->loc_time + 0.05f;
		gun_light->position = bolt->mass.r_position;
	}
}

void class_127ab0::vf_187()
{
	tmatcher_t matcher;
	vec3_t size = mass.dimensions;
	vec3_t from = get_world_pos();
	vec3_t to;
	mass.axial.matrix.mult_vector(&to, vec3_t(0.0f, 0.0f, 1.0f));
	to *= melee_dist;
	to += from;
	matcher.reset_rules(false);
	matcher.accept_superset(2, 0, true);
	matcher.deny_superset(2, 0x400, false);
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
					object->vf_102(melee_damage_type, damage_melee, to - from, this, this);
				else
					object->damage(this, 50.0f);
			}
		}
	}
}

void class_127ab0::vf_192(bool gib, bool in_front, int chance, int type)
{
	class_12b838::vf_192(gib, in_front, chance, type);
	for (int i = 0; i < 3; i++)
		bolts[i].active = false;
}

void class_127ab0::vf_194(bool gib)
{
	if (!flags.gibbed && death_type != 3 && (gib || !(health > -30.0f))) {
		flags.gibbed = true;
		vf_188();
		mass.physics = false;
	}
}

void class_127ab0::vf_188()
{
	float amount = 1.0f - explosion_part;
	draw_enabled = false;
	entity_t *explo = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explo) {
		explo->set_value("explosion_type", "1");
		explo->set_value("damage_amount", "40");
		explo->init();
		((object_e *)explo)->mass.r_position = mass.r_position;
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris) {
		debris->sub_655b0("robot");
		debris->sub_65780("force_multiplier", 3.0f);
		amount *= 50.0f;
		debris->sub_65780("amount_min", amount);
		debris->sub_65780("amount_max", amount);
		debris->sub_65780("scale_min", scale * 0.3f);
		debris->sub_65780("scale_max", scale * 0.9f);
		debris->sub_65780("flare_deg", 180.0f);
		debris->mass.r_position = mass.r_position;
		debris->init();
	}
	field_b80 = 1;
}

void class_127ab0::vf_199(int anim)
{
	switch (anim) {
	case 27:
	case 33:
		if (attack_sound) {
			snd_position(attack_sound, get_world_pos());
			snd_play(attack_sound);
		}
		break;
	case 19:
		if (taunt_end_time == 0.0f)
			taunt_end_time = (float)server->loc_time + 1.0f;
		break;
	}
	class_12b838::vf_199(anim);
}

bool class_127ab0::vf_195()
{
	float old = get_height_scale();
	set_height_scale(0.71f);
	if (get_height_scale() != 0.71f) {
		set_height_scale(old);
		return false;
	}
	return true;
}

bool class_127ab0::vf_196()
{
	float old = get_height_scale();
	set_height_scale(0.41f);
	if (get_height_scale() != 0.41f) {
		set_height_scale(old);
		return false;
	}
	return true;
}

void class_127ab0::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	vfs_write(file, &version, sizeof(version));
	float time = step_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &step_count, sizeof(step_count));
	vfs_write(file, &notice_time, sizeof(notice_time));
	vfs_write(file, &noticed, sizeof(noticed));
	if (taunt_end_time != 0.0f) {
		time = taunt_end_time - now;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &taunt_end_time, sizeof(taunt_end_time));
	}
	class_12b838::store_user_state(file);
}

void class_127ab0::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &step_time, sizeof(step_time));
	vfs_read(file, &step_count, sizeof(step_count));
	vfs_read(file, &notice_time, sizeof(notice_time));
	vfs_read(file, &noticed, sizeof(noticed));
	vfs_read(file, &taunt_end_time, sizeof(taunt_end_time));
	class_12b838::restore_user_state(file);
}

void class_127ab0::vf_205()
{
	float now = (float)server->loc_time;
	step_time += now;
	if (taunt_end_time != 0.0f)
		taunt_end_time += now;
	class_12b838::vf_205();
}

void class_127ab0::vf_207(int event, const monst_event_t *data)
{
	if (flags.dead == true)
		return;
	switch (event) {
	case 5:
		sub_1a420();
		break;
	case 6:
		{
			for (int i = 0; i < 3; i++)
				bolts[i].active = false;
		}
		break;
	default:
		class_12b838::vf_207(event, data);
		break;
	}
}

void class_127ab0::draw(const vec3_t &camera)
{
	class_12b838::draw(camera);
	for (int i = 0; i < 3; i++)
		bolts[i].draw();
	if (flash == true)
		sub_1a500();
	sparks.draw(camera, true);
	sub_34e70(camera);
}

void class_127ab0::sub_1a390()
{
	float now = server->loc_time;
	if (!on_ground)
		return;
	float delay;
	switch (state) {
	case 5:
		delay = 0.45f;
		break;
	case 6:
		delay = 0.45f;
		break;
	default:
		return;
	}
	if (step_time + delay < now) {
		int i = step_count++ & 1;
		snd_position(step_sounds[i], get_world_pos());
		snd_play(step_sounds[i]);
		step_time = now;
	}
}

void class_127ab0::sub_1a420()
{
	vec3_t muzzle(0.0f, scale * -30.0f, scale * 115.0f);
	matrix_t m;
	m.unify();
	m.rotate(mass.c_rotation);
	m.mult_point(&muzzle);
	muzzle += get_world_pos();
	flash_position = muzzle;
	flash = true;
	flash_time = 0.2f;
	flash_alpha = 1.0f;
	flash_rate = 5.0f;
	sub_1a6d0(muzzle);
}

void class_127ab0::sub_1a500()
{
	vec3_t position = flash_position;
	matrix_t m;
	m.unify();
	m.translate(position);
	if (wm_get_object) {
		object_e *view = (object_e *)wm_get_object(0);
		if (view && (view->type & 2) && (view->type_user & 0x200)) {
			vec3_t eye;
			eye = view->get_world_pos();
			vec3_t angles = position - eye;
			cartes_2_ypr(&angles, angles);
			m.rotate(angles);
		}
	}
	rend_push_mult(&m, &m);
	if (flash_shader) {
		vec3_t *vertices = flash_vertices;
		vec2_t *uv = flash_uv;
		unsigned long *colors = flash_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, flash_shader, 6, 0, &vertices, &colors, &uv, 0, 0, 0, 0, 0, 0);
	}
	rend_pop();
}

void class_127ab0::sub_1a650()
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

void class_127ab0::sub_1a6d0(const vec3_t &position)
{
	vec3_t tilt(90.0f, 0.0f, 0.0f);
	for (int i = 0; i < 5; i++) {
		psys_particle_t *particle = sparks.add_particle();
		if (!particle)
			break;
		particle->pos = position;
		float yaw = rand() % 101;
		yaw *= 0.01;
		yaw *= 30.0f;
		vec3_t roll(0.0f, 0.0f, (float)(rand() % 360));
		particle->velocity.set(0.0f, 0.0f, 1.0f);
		particle->velocity.rotate_yaw(yaw);
		particle->velocity.rotate(roll);
		particle->velocity.rotate(tilt);
		particle->velocity *= (rand() % 100 + 20.0f);
		particle->velocity *= 2.0f;
		particle->life = 1.0f;
		particle->shrink = 0.0f;
		particle->size = 1.0f;
		particle->alpha = 1.0f;
		particle->fade = 1.0f;
		particle->gravity = true;
		particle->additive = 2;
		particle->collision = 0;
		particle->ground_state = 1;
		particle->is_trail = 0;
	}
}

// Stretches the three trails between neighbouring bones of the model.
void class_127ab0::sub_1a890()
{
	if (!bolts[0].active)
		return;
	for (int i = 0; i < 3; i++) {
		int start_bone, end_bone;
		switch (i) {
		case 0:
			start_bone = skmod_get_bone_index(model_inst, "Box01");
			end_bone = skmod_get_bone_index(model_inst, "Box03");
			break;
		case 1:
			start_bone = skmod_get_bone_index(model_inst, "Box03");
			end_bone = skmod_get_bone_index(model_inst, "Box05");
			break;
		case 2:
			start_bone = skmod_get_bone_index(model_inst, "Box05");
			end_bone = skmod_get_bone_index(model_inst, "Box07");
			break;
		default:
			continue;
		}
		if (start_bone == -1 || end_bone == -1)
			continue;
		electric_finger_t *bolt = &bolts[i];
		vec3_t start(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f);
		matrix_t scaling, bone;
		scaling.unify();
		scaling.scale(vec3_t(scale, scale, scale));
		skmod_get_bone_transform(model_inst, start_bone, &bone);
		bone *= scaling;
		bone.mult_point(&start);
		skmod_get_bone_transform(model_inst, end_bone, &bone);
		bone *= scaling;
		bone.mult_point(&end);
		matrix_t axial = mass.axial.matrix;
		axial.mult_point(&start);
		axial.mult_point(&end);
		bolt->start = start;
		bolt->end = end;
		bolt->update(server);
	}
}

void class_127ab0::vf_190(const monst_alert_t *alert)
{
	class_12b838::vf_190(alert);
}

void monst_femech1_e::init()
{
	class_127ab0::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	run_chance = 40;
	melee_damage_type = 1;
	explosion_part = 0.6f;
}

void monst_femech2_e::init()
{
	class_127ab0::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	run_chance = 50;
	melee_damage_type = 7;
	explosion_part = 0.3f;
	entity_t *precached = srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (precached) {
		precached->init();
		srv_kill(server, precached);
	}
}

void monst_femech3_e::set_alpha(float alpha)
{
	if (death_type == 3) {
		class_12b838::set_alpha(alpha);
	} else {
		set_brightness(alpha);
	}
}

void monst_femech3_e::init()
{
	flags.gun_light = true;
	class_127ab0::init();
	gun_light->light->mass.color.set(50.0f, 50.0f, 255.0f);
	ranged_dist = 600.0f;
	melee_dist = 150.0f;
	run_chance = 65;
	idle_delay = 0.3f;
	melee_damage_type = 7;
	entity_t *precached = srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (precached) {
		precached->init();
		srv_kill(server, precached);
	}
}

// The linker folded this copy with monst_femech3_e::vf_199 (0x1ac50).
void monst_femech2_e::vf_199(int anim)
{
	if (anim == 27 || anim == 33) {
		for (int i = 0; i < 3; i++)
			bolts[i].active = true;
		sub_33d50(0.6f, 6, 0);
		sub_33d50(0.3f, 5, 0);
	}
	class_127ab0::vf_199(anim);
}

void monst_femech3_e::vf_199(int anim)
{
	if (anim == 27 || anim == 33) {
		for (int i = 0; i < 3; i++)
			bolts[i].active = true;
		sub_33d50(0.6f, 6, 0);
		sub_33d50(0.3f, 5, 0);
	}
	class_127ab0::vf_199(anim);
}

monst_femechB_e::monst_femechB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_femechB_e::init()
{
	monst_femech3_e::init();
}

monst_femechB_e::~monst_femechB_e()
{
}

void monst_femechB_e::destroy()
{
	class_127ab0::destroy();
}

void monst_femechB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
	} else {
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}
