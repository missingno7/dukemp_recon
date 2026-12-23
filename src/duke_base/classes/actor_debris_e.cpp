// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/class_130c50.h"
#include "game/game_types.h"
#include "p3/if_rend.h"
#include <math.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

const char *classname_actor_debris = "actor_debris";

static bool def_start_active = true;
static const char *enum_type[] = { "Glopp Particles", (const char *)0, "Pipe Bomb Scrap", (const char *)1, "Smoke", (const char *)2, "Bullet Casing", (const char *)3, "Brick", (const char *)4, "Metal", (const char *)5, "Wood", (const char *)6, "Sparks", (const char *)7, "Generic", (const char *)8, "Cinder Block", (const char *)9, "Glass", (const char *)10, "Earth", (const char *)11, "Robot", (const char *)12, 0 };

evalue_def_t actor_debris_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, start_active), -1, -1, 0, ME_BOOL, 0 };
static int def_type = 8;
evalue_def_t actor_debris_e::evd_type = { &actor_debris_e::evd_start_active, "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(actor_debris_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
static float def_delay = 0.0f;
evalue_def_t actor_debris_e::evd_delay = { &actor_debris_e::evd_type, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, delay), -1, -1, 0, ME_REAL, 0 };
static int def_amount_min = 10;
evalue_def_t actor_debris_e::evd_amount_min = { &actor_debris_e::evd_delay, "amount_min", 0, &def_amount_min, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, amount_min), -1, -1, 0, ME_INT, 0 };
static int def_amount_max = 10;
evalue_def_t actor_debris_e::evd_amount_max = { &actor_debris_e::evd_amount_min, "amount_max", 0, &def_amount_max, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, amount_max), -1, -1, 0, ME_INT, 0 };
static int def_number_of_uses = 1;
evalue_def_t actor_debris_e::evd_number_of_uses = { &actor_debris_e::evd_amount_max, "number_of_uses", 0, &def_number_of_uses, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_debris_e, number_of_uses), -1, -1, 0, ME_INT, 0 };
static bool def_auto_reset = false;
evalue_def_t actor_debris_e::evd_auto_reset = { &actor_debris_e::evd_number_of_uses, "auto_reset", 0, &def_auto_reset, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, auto_reset), -1, -1, 0, ME_BOOL, 0 };
static vec3_t def_rotation(90.0f, 0.0f, 0.0f);
evalue_def_t actor_debris_e::evd_rotation = { &actor_debris_e::evd_auto_reset, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
static float def_force_multiplier = 1.0f;
evalue_def_t actor_debris_e::evd_force_multiplier = { &actor_debris_e::evd_rotation, "force_multiplier", 0, &def_force_multiplier, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, force_multiplier), -1, -1, 0, ME_REAL, 0 };
static float def_flare_degree = 13.0f;
evalue_def_t actor_debris_e::evd_flare_degree = { &actor_debris_e::evd_force_multiplier, "flare_degree", 0, &def_flare_degree, ET_REAL, 0x0, 4, -1, offsetof(actor_debris_e, flare_degree), -1, -1, 0, ME_REAL, 0 };
static bool def_use_gravity = true;
evalue_def_t actor_debris_e::evd_use_gravity = { &actor_debris_e::evd_flare_degree, "use_gravity", 0, &def_use_gravity, ET_BOOL, 0x0, 1, -1, offsetof(actor_debris_e, use_gravity), -1, -1, 0, ME_BOOL, 0 };

actor_debris_e::actor_debris_e()
{
	type_user |= 0x80000;
	strcpy(name, classname_actor_debris);
	storeable_state = 0;
	field_bed = true;
	debug_draw_level = 3;
	mass.physics = 0;
	mass.c_rotation = def_rotation;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	vf_98(vec3_t(50.0f, 50.0f, 50.0f));
	field_f90 = true;
	radius_squared = 10000.0f;
	field_c1c = false;
	field_f68 = 1.0f;
	gravity.set(0.0f, -800.0f, 0.0f);
	field_f6c = -900.0f;
	use_gravity = def_use_gravity;
	field_c0c = 0.5f;
	field_c10 = 1.5f;
	flare_degree = def_flare_degree;
	force_multiplier = def_force_multiplier;
	amount_min = def_amount_min;
	amount_max = def_amount_max;
	type = def_type;
	number_of_uses = def_number_of_uses;
	field_c08 = false;
	auto_reset = def_auto_reset;
	activate.assign((pin_assign_t)1);
	activate.set_type((pin_type_t)0);
	regp(&activate, "active");
	output.assign((pin_assign_t)2);
	output.set_type((pin_type_t)0);
	regp(&output, "output");
	start_active = def_start_active;
	field_f50 = 0;
	delay = def_delay;
	field_f58 = 0.0f;
	field_f60 = delay;
	field_c00 = 1.0f;
	field_f4c = false;
	field_f4d = false;
	field_c0a = false;
	field_c25 = false;
	field_c18 = -1;
	particles.debris_type = 1;
	particles.color = 0xffffff;
	field_c20 = 0.0f;
	field_f88 = 0.0f;
	field_f8c = 0.0f;
	field_f84 = 0;
	use_shader_name = false;
	field_c24 = true;
	sound_name = "sounds/e01/weap/casing.ogg";
	sound = 0;
}

actor_debris_e::~actor_debris_e()
{
}

void actor_debris_e::destroy()
{
	actor_model_e::destroy();
	particles.release();
	if (sound) {
		snd_delete(sound);
	}
}

void actor_debris_e::init()
{
	actor_model_e::init();
	field_f98 = get_world_pos();
	mass.coll_matcher.reset_rules(false);
	mass.stop_matcher.reset_rules(false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.accept_superset(0x100, 0, true);
	particles.coll_matcher.reset_rules(false);
	particles.stop_matcher.reset_rules(false);
	particles.stop_matcher.deny_superset(2, 0x20000, false);
	particles.stop_matcher.deny_superset(0x100, 0x10000, false);
	particles.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.stop_matcher.accept_superset(0x100, 0, true);
	activate.send(sid, uid, start_active);
	float now = (float)get_time();
	field_f58 = now;
	field_f60 = delay;
	field_f64 = now;
	if (owner && (owner->type & 0x100)) {
		field_f4d = true;
	}
	if (number_of_uses <= 0) {
		field_c08 = true;
	}
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings) {
		field_f68 = settings->gravity_scale * 0.01f;
	}
	field_f7c = (int)((field_c10 - field_c0c) * 100.0f);
	sub_662c0(field_f88, field_f8c);
	switch (type) {
	case 0:
		init_glopp();
		break;
	case 1:
		init_pipe_bomb();
		break;
	case 2:
		init_smoke();
		break;
	case 3:
		init_casing();
		break;
	case 4:
		init_brick();
		break;
	case 5:
		init_metal();
		break;
	case 6:
		init_wood();
		break;
	case 7:
		init_sparks();
		break;
	case 8:
		init_generic();
		break;
	case 9:
		init_cinder_block();
		break;
	case 10:
		init_glass();
		break;
	case 11:
		init_earth();
		break;
	case 12:
		init_robot();
		break;
	}
	gravity *= field_f68;
	field_f6c *= field_f68;
	particles.gravity = gravity;
}

void actor_debris_e::init_glopp()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/effects/glopp_glow.shd");
	}
	particles.alloc(get_amount(100), 0);
	gravity.set(0.0f, -350.0f, 0.0f);
	field_f6c = -600.0f;
}

void actor_debris_e::init_pipe_bomb()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/proj/debri1.shd", "models/e01/proj/glopp.grn", 1.0f);
}

void actor_debris_e::init_smoke()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/particles/smoke1.shd");
	}
	particles.alloc(get_amount(50), 0);
}

void actor_debris_e::init_casing()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/particles/bullet_casing.shd");
	}
	particles.alloc(get_amount(50), 0);
	if (field_c24) {
		particles.sounds.count = 3;
		particles.sounds.load(sound_name.get_text(), server);
	}
	gravity.set(0.0f, -700.0f, 0.0f);
	field_f6c = -1000.0f;
}

void actor_debris_e::init_brick()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/brick.shd", "models/e01/effect/brick_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/brick.shd", "models/e01/effect/brick_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/brick.shd", "models/e01/effect/brick_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_metal()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/metal.shd", "models/e01/effect/metal_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/metal.shd", "models/e01/effect/metal_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/metal.shd", "models/e01/effect/metal_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_wood()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/wood.shd", "models/e01/effect/wood_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/wood.shd", "models/e01/effect/wood_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/wood.shd", "models/e01/effect/wood_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_sparks()
{
	if (use_shader_name) {
		particles.set_shader(shader_name.get_text());
	} else {
		particles.set_shader("shaders/particles/spark1.shd");
	}
	particles.oriented = true;
	particles.alloc(get_amount(150), 0);
	gravity.set(0.0f, -500.0f, 0.0f);
	field_f6c = -800.0f;
}

void actor_debris_e::init_generic()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/earth.shd", "models/e01/effect/earth_big.grn", 0.8f);
	set_mesh(particles.meshes[1], "models/e01/effect/earth.shd", "models/e01/effect/earth_med.grn", 0.12f);
	set_mesh(particles.meshes[2], "models/e01/effect/earth.shd", "models/e01/effect/earth_sml.grn", 0.3f);
	set_mesh(particles.meshes[3], "models/e01/effect/metal.shd", "models/e01/effect/metal_big.grn", 0.8f);
	set_mesh(particles.meshes[4], "models/e01/effect/metal.shd", "models/e01/effect/metal_med.grn", 0.12f);
	set_mesh(particles.meshes[5], "models/e01/effect/metal.shd", "models/e01/effect/metal_sml.grn", 0.3f);
	particles.copy_meshes();
}

void actor_debris_e::init_cinder_block()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/cinder.shd", "models/e01/effect/cinder_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/cinder.shd", "models/e01/effect/cinder_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/cinder.shd", "models/e01/effect/cinder_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_glass()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/glass.shd", "models/e01/effect/glass_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/glass.shd", "models/e01/effect/glass_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/glass.shd", "models/e01/effect/glass_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_earth()
{
	particles.alloc(0, get_amount(100));
	set_mesh(particles.meshes[0], "models/e01/effect/earth.shd", "models/e01/effect/earth_big.grn", 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/earth.shd", "models/e01/effect/earth_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/earth.shd", "models/e01/effect/earth_sml.grn", 0.6f);
	particles.copy_meshes();
}

void actor_debris_e::init_robot()
{
	particles.alloc(0, get_amount(100));
	set_sound("sounds/e01/explo/metal-debris.ogg");
	particles.meshes[0].used = true;
	particles.meshes[0].item = sub_3e3e0("models/e01/effect/robot.shd", "models/e01/effect/robot_big.grn");
	if (particles.meshes[0].item) {
		particles.electric.set_model(particles.meshes[0].item);
	}
	set_mesh_range(particles.meshes[0], 0.15f);
	set_mesh(particles.meshes[1], "models/e01/effect/robot.shd", "models/e01/effect/robot_med.grn", 0.25f);
	set_mesh(particles.meshes[2], "models/e01/effect/robot.shd", "models/e01/effect/robot_sml.grn", 0.6f);
	particles.copy_meshes();
}

// 0 to 1 in steps of a hundredth
inline float random_fraction_of_one()
{
	float fraction = (float)(rand() % 101 * 0.01);
	return fraction;
}

void actor_debris_e::spawn_glopp()
{
	vec3_t velocity = mass.position_velocity;
	float amount = rand() % (amount_max - amount_min + 1) + amount_min;
	int count = (int)(game_module->sub_e7f40() * amount);
	if (!count)
		count = 1;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	int collision = 1;
	if (field_c18 >= 0)
		collision = field_c18;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			break;
		if (field_c25 == true) {
			random_position(&p->pos);
			p->pos += pos;
		} else {
			p->pos = pos;
		}
		float angle = random_fraction_of_one();
		angle *= flare_degree;
		vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(angle);
		p->velocity.rotate(turn);
		p->velocity.rotate(mass.c_rotation);
		p->velocity *= (rand() % 100 + 20.0f);
		p->velocity *= force_multiplier;
		p->velocity += velocity;
		p->life = (rand() % 50) * 0.1f + 1.0f;
		p->size = random_size();
		p->shrink = 0.0f;
		p->gravity = use_gravity;
		p->additive = 1;
		p->collision = collision;
		p->is_trail = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f / p->life;
	}
}

void actor_debris_e::spawn_pipe_bomb()
{
	vec3_t velocity = mass.position_velocity;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < 6; i++) {
		if (!particles.meshes[i].used)
			continue;
		float amount = rand() % (particles.meshes[i].max_count - particles.meshes[i].min_count + 1) + particles.meshes[i].min_count;
		int count = (int)(game_module->sub_e7f40() * amount);
		if (!count)
			count = 1;
		c_item_t *model = (c_item_t *)particles.meshes[i].item;
		float min_size = particles.meshes[i].min_size;
		int range = (int)((particles.meshes[i].max_size - min_size) * 100.0f);
		for (int j = 0; j < count; j++) {
			psys_debris_t *d = particles.add_debris();
			if (!d)
				break;
			d->mesh = &particles.meshes[i];
			if (field_c25 == true) {
				random_position(&d->position);
				d->position += pos;
			} else {
				d->position = pos;
			}
			float angle = rand() % 101 * 0.01;
			angle *= flare_degree;
			vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
			d->velocity.set(0.0f, 0.0f, 1.0f);
			d->velocity.rotate_yaw(angle);
			d->velocity.rotate(turn);
			d->velocity.rotate(mass.c_rotation);
			d->velocity *= (rand() % 100 + 100.0f);
			d->velocity *= force_multiplier;
			d->velocity += velocity;
			d->spin.set(rand() % 1440 - 720.0f, rand() % 1440 - 720.0f, 0.0f);
			d->life = 2.0f;
			d->size = random_fraction(range, min_size);
			d->shrink = 0.0f;
			d->field_3d = false;
			d->gravity = use_gravity;
			d->model = model;
			d->collision = 2;
		}
	}
}

void actor_debris_e::spawn_smoke()
{
	vec3_t velocity = mass.position_velocity;
	float amount = rand() % (amount_max - amount_min + 1) + amount_min;
	int count = (int)(game_module->sub_e7f40() * amount);
	if (!count)
		count = 1;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			break;
		if (field_c25 == true) {
			random_position(&p->pos);
			p->pos += pos;
		} else {
			p->pos = pos;
		}
		p->rotation = (float)(rand() % 360);
		float angle = random_fraction_of_one();
		angle *= flare_degree;
		vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(angle);
		p->velocity.rotate(turn);
		p->velocity.rotate(mass.c_rotation);
		p->velocity *= (rand() % 60 + 40.0f);
		p->velocity *= force_multiplier;
		p->velocity += velocity;
		p->life = field_c00;
		p->size = random_size();
		p->shrink = 0.0f;
		p->gravity = false;
		p->additive = 0;
		p->collision = PSYS_COLLIDE_NONE;
		p->is_trail = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f / p->life;
	}
}

void actor_debris_e::spawn_casing()
{
	vec3_t velocity = mass.position_velocity;
	float amount = rand() % (amount_max - amount_min + 1) + amount_min;
	int count = (int)(game_module->sub_e7f40() * amount);
	if (!count)
		count = 1;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	int collision = 2;
	if (field_c18 >= 0)
		collision = field_c18;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			break;
		if (field_c25 == true) {
			random_position(&p->pos);
			p->pos += pos;
		} else {
			p->pos = pos;
		}
		float angle = random_fraction_of_one();
		angle *= flare_degree;
		vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(angle);
		p->velocity.rotate(turn);
		p->velocity.rotate(mass.c_rotation);
		p->velocity *= (rand() % 50 + 100.0f);
		p->velocity *= force_multiplier;
		p->velocity += velocity;
		p->life = field_c00 * 3.0f;
		p->size = random_size();
		p->shrink = 0.0f;
		p->gravity = use_gravity;
		p->additive = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f / p->life;
		p->set_collision(collision);
		p->is_trail = 0;
		p->rest_rotation = p->rotation = field_c20;
		p->spin = random_spin();
	}
}

void actor_debris_e::spawn_sparks()
{
	vec3_t velocity = mass.position_velocity;
	float amount = rand() % (amount_max - amount_min + 1) + amount_min;
	int count = (int)(game_module->sub_e7f40() * amount);
	if (!count)
		count = 1;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	int collision = 0;
	if (field_c18 >= 0)
		collision = field_c18;
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			break;
		if (field_c25 == true) {
			random_position(&p->pos);
			p->pos += pos;
		} else {
			p->pos = pos;
		}
		float angle = random_fraction_of_one();
		angle *= flare_degree;
		vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(angle);
		p->velocity.rotate(turn);
		p->velocity.rotate(mass.c_rotation);
		p->velocity *= (rand() % 100 + 100.0f);
		p->velocity *= force_multiplier;
		p->velocity += velocity;
		p->life = field_c00 * 1.5f;
		p->size = random_size();
		p->shrink = 0.0f;
		p->gravity = use_gravity;
		p->additive = 0;
		p->alpha = 1.0f;
		p->fade = 0.75f / p->life;
		p->set_collision(collision);
		p->is_trail = 0;
		p->trail = 2;
		p->color = 0xffffffff;
	}
}

// The linker folded this copy with actor_debris_e::spawn_pieces (0x64960).
void actor_debris_e::spawn_generic()
{
	vec3_t velocity = mass.position_velocity;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < 6; i++) {
		if (!particles.meshes[i].used)
			continue;
		float amount = rand() % (particles.meshes[i].max_count - particles.meshes[i].min_count + 1) + particles.meshes[i].min_count;
		int count = (int)(game_module->sub_e7f40() * amount);
		if (!count)
			count = 1;
		c_item_t *model = (c_item_t *)particles.meshes[i].item;
		float min_size = particles.meshes[i].min_size;
		int range = (int)((particles.meshes[i].max_size - min_size) * 100.0f);
		for (int j = 0; j < count; j++) {
			psys_debris_t *d = particles.add_debris();
			if (!d)
				break;
			d->mesh = &particles.meshes[i];
			if (field_c25 == true) {
				random_position(&d->position);
				d->position += pos;
			} else {
				d->position = pos;
			}
			float angle = rand() % 101 * 0.01;
			angle *= flare_degree;
			vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
			d->velocity.set(0.0f, 0.0f, 1.0f);
			d->velocity.rotate_yaw(angle);
			d->velocity.rotate(turn);
			d->velocity.rotate(mass.c_rotation);
			d->velocity *= (rand() % 100 + 100.0f);
			d->velocity *= force_multiplier;
			d->velocity += velocity;
			d->spin.set(rand() % 1440 - 720.0f, rand() % 1440 - 720.0f, 0.0f);
			d->life = 10.0f;
			d->size = random_fraction(range, min_size);
			d->shrink = 0.0f;
			d->field_3d = false;
			d->gravity = use_gravity;
			d->model = model;
			d->collision = 2;
		}
	}
}

void actor_debris_e::spawn_pieces()
{
	vec3_t velocity = mass.position_velocity;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < 6; i++) {
		if (!particles.meshes[i].used)
			continue;
		float amount = rand() % (particles.meshes[i].max_count - particles.meshes[i].min_count + 1) + particles.meshes[i].min_count;
		int count = (int)(game_module->sub_e7f40() * amount);
		if (!count)
			count = 1;
		c_item_t *model = (c_item_t *)particles.meshes[i].item;
		float min_size = particles.meshes[i].min_size;
		int range = (int)((particles.meshes[i].max_size - min_size) * 100.0f);
		for (int j = 0; j < count; j++) {
			psys_debris_t *d = particles.add_debris();
			if (!d)
				break;
			d->mesh = &particles.meshes[i];
			if (field_c25 == true) {
				random_position(&d->position);
				d->position += pos;
			} else {
				d->position = pos;
			}
			float angle = rand() % 101 * 0.01;
			angle *= flare_degree;
			vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
			d->velocity.set(0.0f, 0.0f, 1.0f);
			d->velocity.rotate_yaw(angle);
			d->velocity.rotate(turn);
			d->velocity.rotate(mass.c_rotation);
			d->velocity *= (rand() % 100 + 100.0f);
			d->velocity *= force_multiplier;
			d->velocity += velocity;
			d->spin.set(rand() % 1440 - 720.0f, rand() % 1440 - 720.0f, 0.0f);
			d->life = 10.0f;
			d->size = random_fraction(range, min_size);
			d->shrink = 0.0f;
			d->field_3d = false;
			d->gravity = use_gravity;
			d->model = model;
			d->collision = 2;
		}
	}
}

void actor_debris_e::spawn_robot()
{
	vec3_t velocity = mass.position_velocity;
	bool first = true;
	if (field_c25 == true) {
		box_matrix.unify();
		box_matrix.rotate(field_c74);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < 6; i++) {
		if (!particles.meshes[i].used)
			continue;
		float amount = rand() % (particles.meshes[i].max_count - particles.meshes[i].min_count + 1) + particles.meshes[i].min_count;
		int count = (int)(game_module->sub_e7f40() * amount);
		if (!count)
			count = 1;
		c_item_t *model = (c_item_t *)particles.meshes[i].item;
		float min_size = particles.meshes[i].min_size;
		int range = (int)((particles.meshes[i].max_size - min_size) * 100.0f);
		for (int j = 0; j < count; j++) {
			psys_debris_t *d = particles.add_debris();
			if (!d)
				break;
			d->mesh = &particles.meshes[i];
			if (field_c25 == true) {
				random_position(&d->position);
				d->position += pos;
			} else {
				d->position = pos;
			}
			float angle = rand() % 101 * 0.01;
			angle *= flare_degree;
			vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
			d->velocity.set(0.0f, 0.0f, 1.0f);
			d->velocity.rotate_yaw(angle);
			d->velocity.rotate(turn);
			d->velocity.rotate(mass.c_rotation);
			d->velocity *= (rand() % 100 + 100.0f);
			d->velocity *= force_multiplier;
			d->velocity += velocity;
			d->spin.set(rand() % 1440 - 720.0f, rand() % 1440 - 720.0f, 0.0f);
			d->life = 10.0f;
			d->size = random_fraction(range, min_size);
			d->shrink = 0.0f;
			d->field_3d = false;
			d->gravity = use_gravity;
			d->model = model;
			d->collision = 2;
			if (first == true) {
				d->trail = 2;
				d->size = particles.meshes[i].max_size * 0.8f;
				first = false;
			}
		}
	}
}

float actor_debris_e::random_size()
{
	if (field_f7c <= 0)
		return field_c0c;
	return (rand() % field_f7c) * 0.01f + field_c0c;
}

float actor_debris_e::random_spin()
{
	if (field_f84 <= 0)
		return field_f88;
	return (rand() % field_f84) * 0.01f + field_f88;
}

void actor_debris_e::c_handler()
{
	if (field_bed) {
		actor_mover_e::c_handler();
		field_f50 = (float)server->loc_time;
		if (field_f58 > 0.0f) {
			field_f54 = field_f50 - field_f58;
		}
		field_f58 = field_f50;
		if (activate.changed) {
			if (activate.value == 1) {
				start_active = true;
			} else {
				start_active = false;
			}
			activate.reset();
		}
		if (field_c0a == true) {
			field_c0a = false;
			output.send(sid, uid, 0);
		}
		if (field_f4c == true) {
			if (!particles.active() && !field_f4d) {
				if (!replicated) {
					srv_kill(server, this);
				}
				return;
			}
		} else if (start_active == true) {
			field_f60 -= field_f54;
			if (field_f60 <= 0.0f) {
				if (auto_reset == true) {
					start_active = false;
				}
				output.send(sid, uid, 1);
				field_c0a = true;
				spawn();
			}
		}
		set_transforms_dirty();
		field_f98 = get_world_pos();
		radius_squared = 100.0f;
		particles.origin = get_world_pos();
		particles.radius_squared = 100.0f;
		particles.update(server);
		radius_squared = particles.radius_squared;
	}
}

void actor_debris_e::spawn()
{
	if (field_c1c || field_f90) {
		switch (type) {
		case 0:
			spawn_glopp();
			break;
		case 1:
			spawn_pipe_bomb();
			break;
		case 2:
			spawn_smoke();
			break;
		case 3:
			spawn_casing();
			break;
		case 7:
			spawn_sparks();
			break;
		case 8:
			spawn_generic();
			break;
		case 4:
		case 5:
		case 6:
		case 9:
		case 10:
		case 11:
			spawn_pieces();
			break;
		case 12:
			spawn_robot();
			break;
		}
	}
	if (!field_c08) {
		number_of_uses--;
	}
	if (!field_c08 && number_of_uses <= 0) {
		field_f4c = true;
	}
	if (sound) {
		snd_position(sound, get_world_pos());
		snd_play(sound);
	}
	field_f60 = delay;
}

int actor_debris_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	points[point_count] = mass.c_rotation;
	ypr_2_cartes(&points[point_count], points[point_count]);
	points[point_count] *= mass.dimensions[2] * 2.0f;
	const vec3_t &position = mass.r_position;
	points[point_count] += position;
	points[point_count + 1] = mass.r_position;
	commands[command_count].type = DTE_LINE;
	commands[command_count].offset = point_count;
	commands[command_count].count = 2;
	commands[command_count].color = 0xff80ff80;
	point_count += 2;
	command_count++;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xff80ff80);
	return command_count;
}

void actor_debris_e::draw(const vec3_t &camera)
{
	if (draw_enabled) {
		actor_model_e::draw(camera);
		set_transforms_dirty();
		update_transforms();
		if (!rend_sphere_visible(field_f98, (float)sqrt(radius_squared))) {
			field_f90 = false;
			return;
		}
		field_f90 = true;
		particles.draw(camera, true);
	}
}

void actor_debris_e::sub_655b0(const char *type_name)
{
	int v1 = _stricmp("glopp particles", type_name);
	if (!v1) {
		type = v1;
	} else {
		if (!_stricmp("pipe bomb scrap", type_name)) {
			type = 1;
		} else {
			if (!_stricmp("smoke", type_name)) {
				type = 2;
			} else {
				if (!_stricmp("casing", type_name)) {
					type = 3;
				} else {
					if (!_stricmp("brick", type_name)) {
						type = 4;
					} else {
						if (_stricmp("metal", type_name)) {
							if (_stricmp("ladder", type_name)) {
								if (!_stricmp("wood", type_name)) {
									type = 6;
								} else {
									if (!_stricmp("sparks", type_name)) {
										type = 7;
									} else {
										if (!_stricmp("generic", type_name)) {
											type = 8;
										} else {
											if (_stricmp("cinder block", type_name)) {
												if (_stricmp("concrete", type_name)) {
													if (!_stricmp("glass", type_name)) {
														type = 10;
													} else {
														if (!_stricmp("earth", type_name)) {
															type = 11;
														} else {
															if (!_stricmp("robot", type_name)) {
																type = 12;
															}
														}
													}
												} else {
													type = 9;
												}
											} else {
												type = 9;
											}
										}
									}
								}
							} else {
								type = 5;
							}
						} else {
							type = 5;
						}
					}
				}
			}
		}
	}
}

void actor_debris_e::sub_65780(const char *name, float value)
{
	if (!strcmp("amount_min", name)) {
		amount_min = (int)value;
	} else if (!strcmp("amount_max", name)) {
		amount_max = (int)value;
	} else if (!strcmp("scale_min", name)) {
		field_c0c = value;
	} else if (!strcmp("scale_max", name)) {
		field_c10 = value;
	} else if (!strcmp("force_multiplier", name)) {
		force_multiplier = value;
	} else if (!strcmp("flare_deg", name)) {
		flare_degree = value;
	} else if (!strcmp("time_multiplier", name)) {
		field_c00 = value;
	} else if (!strcmp("use_box", name)) {
		if (value == 1.0f) {
			field_c25 = true;
		} else {
			field_c25 = false;
		}
	} else if (!strcmp("box_size_x", name)) {
		field_c28[0] = value;
	} else if (!strcmp("box_size_y", name)) {
		field_c28[1] = value;
	} else if (!strcmp("box_size_z", name)) {
		field_c28[2] = value;
	} else if (!strcmp("color_b", name)) {
		particles.color = (particles.color & 0xff00ffff) | ((unsigned char)(value * 255.0f) << 16);
	} else if (!strcmp("color_g", name)) {
		particles.color = (particles.color & 0xffff00ff) | ((unsigned char)(value * 255.0f) << 8);
	} else if (!strcmp("color_r", name)) {
		particles.color = (particles.color & 0xffffff00) | (unsigned char)(value * 255.0f);
	}
}

// The linker folded this copy with actor_gibs_e::get_position (0x6b8e0).
void actor_debris_e::get_position(vec3_t *position)
{
	set_transforms_dirty();
	*position = get_world_pos();
}

void actor_debris_e::random_position(vec3_t *position)
{
	vec3_t corner;
	corner[0] = field_c28[0] * -0.5f;
	int x = (int)(field_c28[0] * 100.0f + 2.0f);
	corner[1] = field_c28[1] * -0.5f;
	int y = (int)(field_c28[1] * 100.0f + 2.0f);
	corner[2] = field_c28[2] * -0.5f;
	int z = (int)(field_c28[2] * 100.0f + 2.0f);
	if (!x)
		(*position)[0] = 0.0f;
	else
		(*position)[0] = (rand() % x) * 0.01f + corner[0];
	if (!y)
		(*position)[1] = 0.0f;
	else
		(*position)[1] = (rand() % y) * 0.01f + corner[1];
	if (!z)
		(*position)[2] = 0.0f;
	else
		(*position)[2] = (rand() % z) * 0.01f + corner[2];
	box_matrix.mult_point(position);
}

void actor_debris_e::precache_type(const char *type, bool all)
{
	// Nested this way the compiler lays the branches out as the original has them; an else-if chain does not.
	if (all) {
		precache_shader("shaders/particles/glopptest.shd");
		precache_model("models/e01/proj/glopp.grn");
		precache_shader("models/e01/proj/debri1.shd");
		precache_shader("shaders/particles/smoke1.shd");
		precache_sound("sounds/e01/weap/casing.ogg", 0);
		precache_shader("shaders/particles/bullet_casing.shd");
		precache_model("models/e01/effect/brick_big.grn");
		precache_model("models/e01/effect/brick_med.grn");
		precache_model("models/e01/effect/brick_sml.grn");
		precache_shader("models/e01/effect/brick.shd");
		precache_model("models/e01/effect/metal_big.grn");
		precache_model("models/e01/effect/metal_med.grn");
		precache_model("models/e01/effect/metal_sml.grn");
		precache_shader("models/e01/effect/metal.shd");
		precache_model("models/e01/effect/wood_big.grn");
		precache_model("models/e01/effect/wood_med.grn");
		precache_model("models/e01/effect/wood_sml.grn");
		precache_shader("models/e01/effect/wood.shd");
		precache_shader("shaders/particles/spark1.shd");
		precache_model("models/e01/effect/earth_big.grn");
		precache_model("models/e01/effect/earth_med.grn");
		precache_model("models/e01/effect/earth_sml.grn");
		precache_shader("models/e01/effect/earth.shd");
		precache_model("models/e01/effect/metal_big.grn");
		precache_model("models/e01/effect/metal_med.grn");
		precache_model("models/e01/effect/metal_sml.grn");
		precache_shader("models/e01/effect/metal.shd");
		precache_model("models/e01/effect/cinder_big.grn");
		precache_model("models/e01/effect/cinder_med.grn");
		precache_model("models/e01/effect/cinder_sml.grn");
		precache_shader("models/e01/effect/cinder.shd");
		precache_model("models/e01/effect/glass_big.grn");
		precache_model("models/e01/effect/glass_med.grn");
		precache_model("models/e01/effect/glass_sml.grn");
		precache_shader("models/e01/effect/glass.shd");
		precache_model("models/e01/effect/earth_big.grn");
		precache_model("models/e01/effect/earth_med.grn");
		precache_model("models/e01/effect/earth_sml.grn");
		precache_shader("models/e01/effect/earth.shd");
		precache_model("models/e01/effect/robot_big.grn");
		precache_model("models/e01/effect/robot_med.grn");
		precache_model("models/e01/effect/robot_sml.grn");
		precache_shader("models/e01/effect/robot.shd");
	} else if (stricmp("glopp particles", type)) {
		if (stricmp("pipe bomb scrap", type)) {
			if (stricmp("smoke", type)) {
				if (stricmp("casing", type)) {
					if (stricmp("brick", type)) {
						if (stricmp("metal", type)) {
							if (stricmp("wood", type)) {
								if (stricmp("sparks", type)) {
									if (stricmp("generic", type)) {
										if (stricmp("cinder block", type)) {
											if (stricmp("glass", type)) {
												if (stricmp("earth", type)) {
													if (!stricmp("robot", type)) {
														precache_model("models/e01/effect/robot_big.grn");
														precache_model("models/e01/effect/robot_med.grn");
														precache_model("models/e01/effect/robot_sml.grn");
														precache_shader("models/e01/effect/robot.shd");
													}
												} else {
													precache_model("models/e01/effect/earth_big.grn");
													precache_model("models/e01/effect/earth_med.grn");
													precache_model("models/e01/effect/earth_sml.grn");
													precache_shader("models/e01/effect/earth.shd");
												}
											} else {
												precache_model("models/e01/effect/glass_big.grn");
												precache_model("models/e01/effect/glass_med.grn");
												precache_model("models/e01/effect/glass_sml.grn");
												precache_shader("models/e01/effect/glass.shd");
											}
										} else {
											precache_model("models/e01/effect/cinder_big.grn");
											precache_model("models/e01/effect/cinder_med.grn");
											precache_model("models/e01/effect/cinder_sml.grn");
											precache_shader("models/e01/effect/cinder.shd");
										}
									} else {
										precache_model("models/e01/effect/earth_big.grn");
										precache_model("models/e01/effect/earth_med.grn");
										precache_model("models/e01/effect/earth_sml.grn");
										precache_shader("models/e01/effect/earth.shd");
										precache_model("models/e01/effect/metal_big.grn");
										precache_model("models/e01/effect/metal_med.grn");
										precache_model("models/e01/effect/metal_sml.grn");
										precache_shader("models/e01/effect/metal.shd");
									}
								} else {
									precache_shader("shaders/particles/spark1.shd");
								}
							} else {
								precache_model("models/e01/effect/wood_big.grn");
								precache_model("models/e01/effect/wood_med.grn");
								precache_model("models/e01/effect/wood_sml.grn");
								precache_shader("models/e01/effect/wood.shd");
							}
						} else {
							precache_model("models/e01/effect/metal_big.grn");
							precache_model("models/e01/effect/metal_med.grn");
							precache_model("models/e01/effect/metal_sml.grn");
							precache_shader("models/e01/effect/metal.shd");
						}
					} else {
						precache_model("models/e01/effect/brick_big.grn");
						precache_model("models/e01/effect/brick_med.grn");
						precache_model("models/e01/effect/brick_sml.grn");
						precache_shader("models/e01/effect/brick.shd");
					}
				} else {
					precache_sound("sounds/e01/weap/casing.ogg", 0);
					precache_shader("shaders/particles/bullet_casing.shd");
				}
			} else {
				precache_shader("shaders/particles/smoke1.shd");
			}
		} else {
			precache_model("models/e01/proj/glopp.grn");
			precache_shader("models/e01/proj/debri1.shd");
		}
	} else {
		precache_shader("shaders/particles/glopptest.shd");
	}
}

void actor_model_e::precache_sound(const char *name, int flags)
{
	if (name) {
		snd_delete(snd_new(name, flags, (entity_proc_t *)-1));
	}
}

void actor_model_e::precache_shader(const char *name)
{
	if (name) {
		c_item_t *item = mm_precache(name);
		if (item)
			ci_dec_refs(item);
	}
}

void actor_model_e::precache_model(const char *path)
{
	if (path) {
		skmod_model_t *model = skmod_alloc(path, 0, 0);
		if (model)
			skmod_free(model);
	}
}

void actor_debris_e::get_radius(float *radius)
{
	*radius = (float)sqrt(radius_squared);
}

void actor_debris_e::vf_101(int, float, const damage_source_t *source)
{
	if (!source->blast)
		return;
	double radius = source->radius;
	vec3_t pos = source->pos;
	float radius_squared = radius * radius;
	psys_debris_t *piece = particles.first_debris;
	for (; piece; piece = piece->next) {
		if (piece->position.dist_squared(pos) <= radius_squared && piece->velocity.length_squared() < 100.0f) {
			vec3_t direction = piece->position - pos;
			direction *= (source->radius - piece->position.dist(pos)) * 0.2f;
			piece->velocity = direction;
			piece->stopped = false;
			piece->collision = 2;
		}
	}
}

void actor_debris_e::sub_66250(const char *name)
{
	use_shader_name = true;
	shader_name = name;
}

void actor_debris_e::sub_66270(const char *name)
{
	sound_name = name;
}

void actor_debris_e::set_sound(const char *name)
{
	if (sound) {
		snd_delete(sound);
	}
	sound = snd_new(name, 1, (entity_proc_t *)-1);
}

// The linker folded this copy with actor_gibs_e::random_fraction (0x6b2b0).
float actor_debris_e::random_fraction(int range, float min)
{
	if (range <= 0)
		return min;
	return (rand() % range) * 0.01f + min;
}

void actor_debris_e::sub_662c0(float min, float max)
{
	field_f88 = min;
	field_f8c = max;
	field_f84 = (int)((max - min) * 100.0f);
}
