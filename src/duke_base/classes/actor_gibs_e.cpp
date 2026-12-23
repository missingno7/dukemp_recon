// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"
#include "game/gen/actor_gibs_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

const char *classname_actor_gibs = "actor_gibs";

static bool def_start_active = true;
static bool def_puss = false;

evalue_def_t actor_gibs_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_gibs_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_gibs_e::evd_puss = { &actor_gibs_e::evd_start_active, "puss", 0, &def_puss, ET_BOOL, 0x0, 1, -1, offsetof(actor_gibs_e, puss), -1, -1, 0, ME_BOOL, 0 };

actor_gibs_e::actor_gibs_e()
{
	type_user |= 0x100000;
	storeable_state = 0;
	strcpy(name, classname_actor_gibs);
	debug_draw_level = 3;
	mass.physics = 0;
	mass.c_rotation.set(90.0f, 0.0f, 0.0f);
	vf_98(vec3_t(50.0f, 50.0f, 50.0f));
	visible = true;
	radius_squared = 100.0f;
	gravity_scale = 1.0f;
	gravity.set(0.0f, -800.0f, 0.0f);
	field_f5c = -900.0f;
	use_gravity = true;
	size_min = 0.5f;
	size_max = 1.5f;
	flare_degree = 13.0f;
	force_multiplier = 1.0f;
	amount_min = 5;
	amount_max = 10;
	type = 0;
	number_of_uses = 1;
	unlimited = false;
	auto_reset = false;
	active.assign((pin_assign_t)1);
	active.set_type((pin_type_t)0);
	regp(&active, "active");
	output.assign((pin_assign_t)2);
	output.set_type((pin_type_t)0);
	regp(&output, "output");
	running = true;
	start_active = true;
	time = 0.0f;
	delay = 0.0f;
	last_time = 0.0f;
	delay_left = 0.0f;
	field_c00 = 1.0f;
	used_up = false;
	field_f3a = false;
	output_set = false;
	sub_6b5c0("chunks");
	spread = true;
	space_rotation.set(0.0f, 0.0f, 0.0f);
	space[2] = space[0] = 20.0f;
	space[1] = 40.0f;
	amount_min = 15;
	amount_max = 20;
	size_min = 0.5f;
	size_max = 1.5f;
	flare_degree = 180.0f;
	puss = def_puss;
}

actor_gibs_e::~actor_gibs_e()
{
}

void actor_gibs_e::destroy()
{
	actor_mover_e::destroy();
	for (int i = 0; i < 3; i++) {
		if (sounds.sounds[i])
			snd_delete(sounds.sounds[i]);
		sounds.sounds[i] = 0;
	}
	particles.release();
}

void actor_gibs_e::init()
{
	actor_mover_e::init();
	center = get_world_pos();
	mass.coll_matcher.reset_rules(false);
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_superset(2, 4, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.coll_matcher.reset_rules(false);
	particles.stop_matcher.reset_rules(true);
	particles.stop_matcher.deny_superset(2, 4, false);
	particles.stop_matcher.deny_superset(0x100, 0x10000, false);
	particles.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.stop_matcher.deny_superset(2, 0x20000, false);
	active.send(sid, uid, start_active);
	running = start_active;
	float now = get_time();
	last_time = now;
	delay_left = delay;
	start_time = now;
	if (owner && (owner->type & 0x100))
		field_f3a = true;
	if (number_of_uses <= 0)
		unlimited = true;
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		gravity_scale = settings->gravity_scale * 0.01f;
	size_min *= 1.5f;
	size_max *= 1.5f;
	size_range = (int)((size_max - size_min) * 100.0f);
	switch (type) {
	case 0:
		init_drops();
		break;
	case 1:
		init_chunks();
		break;
	case 2:
		init_duke();
		break;
	}
	gravity *= gravity_scale;
	field_f5c *= gravity_scale;
	particles.gravity = gravity;
	precache();
}

void actor_gibs_e::precache()
{
	ci_dec_refs(mm_precache("shaders/particles/gib_01.shd"));
	ci_dec_refs(mm_precache("shaders/particles/decal_gib01.shd"));
	snd_delete(snd_new("sounds/e01/weap/squish1.ogg", 1, (entity_proc_t *)-1));
	ci_dec_refs(mm_precache("models/e01/effect/meat.shd"));
	ci_dec_refs(mm_precache("models/e01/effect/puss.shd"));
}

void actor_gibs_e::init_drops()
{
	if (puss)
		particles.set_shader("shaders/particles/puss_drop.shd");
	else
		particles.set_shader("shaders/particles/gib_01.shd");
	particles.alloc(500, 0);
	gravity.set(0.0f, -350.0f, 0.0f);
	field_f5c = -600.0f;
}

void actor_gibs_e::init_chunks()
{
	const char *skin;
	if (puss) {
		skin = "models/e01/effect/puss.shd";
		particles.set_shader("shaders/particles/puss_drop.shd");
		particles.decal_1.set("scripts/explosions/decal_gibpuss01.sc");
		particles.decal_2.set("scripts/explosions/decal_gibpuss02.sc");
		particles.decal_3.set("scripts/explosions/decal_gibpuss03.sc");
	} else {
		skin = "models/e01/effect/meat.shd";
		particles.set_shader("shaders/particles/gib_01.shd");
		particles.decal_1.set("scripts/explosions/decal_gib01.sc");
		particles.decal_2.set("scripts/explosions/decal_gib02.sc");
		particles.decal_3.set("scripts/explosions/decal_gib03.sc");
	}
	particles.alloc(500, 50);
	if (snd_new) {
		sounds.count = 1;
		for (int i = 0; i < sounds.count; i++)
			sounds.sounds[i] = snd_new("sounds/e01/weap/squish1.ogg", 1, server);
	}
	psys_mesh_t *mesh = particles.meshes;
	mesh->used = true;
	mesh->item = load_model(skin, "models/e01/effect/meat_big.grn");
	mesh->min_size = size_min;
	mesh->max_size = size_max;
	mesh->min_count = (int)(amount_min * 0.15f);
	mesh->max_count = (int)(amount_max * 0.15f);
	mesh->decal_type = 3;
	mesh = &particles.meshes[1];
	mesh->used = true;
	mesh->item = load_model(skin, "models/e01/effect/meat_med.grn");
	mesh->min_size = size_min;
	mesh->max_size = size_max;
	mesh->min_count = (int)(amount_min * 0.25f);
	mesh->max_count = (int)(amount_max * 0.25f);
	mesh->decal_type = 2;
	mesh = &particles.meshes[2];
	mesh->used = true;
	mesh->item = load_model(skin, "models/e01/effect/meat_sml.grn");
	mesh->min_size = size_min;
	mesh->max_size = size_max;
	mesh->min_count = (int)(amount_min * 0.6f);
	mesh->max_count = (int)(amount_max * 0.6f);
	mesh->decal_type = 1;
	if (!puss) {
		mesh = &particles.meshes[3];
		mesh->used = true;
		mesh->item = load_model("models/e01/effect/eye.shd", "models/e01/effect/meat_eye.grn");
		mesh->min_size = 1.0f;
		mesh->max_size = 1.0f;
		mesh->min_count = 2;
		mesh->max_count = 2;
		mesh->decal_type = 1;
	}
	particles.copy_meshes();
}

void actor_gibs_e::init_duke()
{
	const char *skin = "models/e01/effect/meat.shd";
	particles.set_shader("shaders/particles/gib_01.shd");
	particles.decal_1.set("scripts/explosions/decal_gib01.sc");
	particles.decal_2.set("scripts/explosions/decal_gib02.sc");
	particles.decal_3.set("scripts/explosions/decal_gib03.sc");
	particles.alloc(500, 50);
	if (snd_new) {
		sounds.count = 1;
		for (int i = 0; i < sounds.count; i++)
			sounds.sounds[i] = snd_new("sounds/e01/weap/squish1.ogg", 1, server);
	}
	psys_mesh_t *mesh = particles.meshes;
	mesh->used = true;
	mesh->item = load_model(skin, "models/e01/effect/meat_big.grn");
	mesh->min_size = size_min;
	mesh->max_size = size_max;
	mesh->min_count = (int)(amount_min * 0.15f);
	mesh->max_count = (int)(amount_max * 0.15f);
	mesh->decal_type = 3;
	mesh = &particles.meshes[1];
	mesh->used = true;
	mesh->item = load_model(skin, "models/e01/effect/meat_med.grn");
	mesh->min_size = size_min;
	mesh->max_size = size_max;
	mesh->min_count = (int)(amount_min * 0.25f);
	mesh->max_count = (int)(amount_max * 0.25f);
	mesh->decal_type = 2;
	mesh = &particles.meshes[2];
	mesh->used = true;
	mesh->item = load_model(skin, "models/e01/effect/meat_sml.grn");
	mesh->min_size = size_min;
	mesh->max_size = size_max;
	mesh->min_count = (int)(amount_min * 0.6f);
	mesh->max_count = (int)(amount_max * 0.6f);
	mesh->decal_type = 1;
	mesh = &particles.meshes[3];
	mesh->used = true;
	mesh->item = load_model("models/e01/effect/head.shd", "models/e01/effect/meat_head.grn");
	mesh->min_size = 1.0f;
	mesh->max_size = 1.0f;
	mesh->min_count = 1;
	mesh->max_count = 1;
	mesh->decal_type = 2;
	mesh = &particles.meshes[4];
	mesh->used = true;
	mesh->item = load_model("models/e01/effect/eye.shd", "models/e01/effect/meat_eye.grn");
	mesh->min_size = 1.0f;
	mesh->max_size = 1.0f;
	mesh->min_count = 2;
	mesh->max_count = 2;
	mesh->decal_type = 1;
	particles.copy_meshes();
}

void actor_gibs_e::emit_drops()
{
	float amount = rand() % (amount_max - amount_min + 1) + amount_min;
	int count = (int)(game_module->sub_e7f40() * amount);
	if (!count)
		count = 1;
	if (spread == true) {
		space_matrix.unify();
		space_matrix.rotate(space_rotation);
	}
	vec3_t pos(0.0f, 0.0f, 0.0f);
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			break;
		if (spread == true) {
			random_position(&p->pos);
			p->pos += pos;
		} else {
			p->pos = pos;
		}
		float angle = rand() % 101 * 0.01;
		angle *= flare_degree;
		vec3_t turn(0.0f, 0.0f, (float)(rand() % 360));
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(angle);
		p->velocity.rotate(turn);
		p->velocity.rotate(mass.c_rotation);
		p->velocity *= rand() % 100 + 20.0f;
		p->velocity *= force_multiplier;
		p->life = (rand() % 50) * 0.1f + 1.0f;
		p->size = random_size();
		p->shrink = 0.0f;
		p->gravity = use_gravity;
		p->additive = 1;
		p->is_trail = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f / p->life;
		p->set_collision(PSYS_COLLIDE_GROUND);
	}
}

void actor_gibs_e::emit_chunks()
{
	if (spread == true) {
		space_matrix.unify();
		space_matrix.rotate(space_rotation);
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
		int decal_type = particles.meshes[i].decal_type;
		for (int j = 0; j < count; j++) {
			psys_debris_t *d = particles.add_debris();
			if (!d)
				break;
			if (spread == true) {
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
			d->velocity *= rand() % 200 + 200.0f;
			d->velocity *= force_multiplier;
			d->velocity += mass.position_velocity;
			d->rotation.set(0.0f, 0.0f, 0.0f);
			d->spin.set((float)(rand() % 720), (float)(rand() % 720), 0.0f);
			d->life = 10.0f;
			d->size = random_fraction(range, min_size);
			d->shrink = 0.0f;
			d->gravity = use_gravity;
			d->model = model;
			d->decal_type = decal_type;
			d->mesh = &particles.meshes[i];
			d->trail_time = 0.0f;
			d->decal_count = 0;
			d->alpha = 1.0f;
			d->fade = 1.0f / d->life;
			d->collision = 4;
			d->trail = 1;
		}
	}
	if (sounds.index >= 0 && sounds.index < 3) {
		snd_element_t *sound = sounds.next();
		if (sound) {
			snd_position(sound, pos);
			snd_volume(sound, 1.0f);
			snd_play(sound);
		}
	}
	place_puddle();
}

float actor_gibs_e::random_fraction(int range, float min)
{
	if (range <= 0)
		return min;
	return (rand() % range) * 0.01f + min;
}

float actor_gibs_e::random_size()
{
	if (size_range <= 0)
		return size_min;
	return (rand() % size_range) * 0.01f + size_min;
}

void actor_gibs_e::c_handler()
{
	actor_mover_e::c_handler();
	time = server->loc_time;
	if (last_time > 0.0f)
		time_step = time - last_time;
	last_time = time;
	if (active.changed) {
		if (active.value == 1)
			running = true;
		else
			running = false;
		active.reset();
	}
	if (output_set == true) {
		output_set = false;
		output.send(sid, uid, 0);
	}
	if (used_up == true) {
		if (!particles.active() && !replicated && !field_f3a) {
			srv_kill(server, this);
			return;
		}
	} else if (running == true) {
		delay_left -= time_step;
		if (delay_left <= 0.0f) {
			if (auto_reset == true)
				running = false;
			output.send(sid, uid, 1);
			output_set = true;
			spawn();
		}
	}
	set_transforms_dirty();
	center = get_world_pos();
	radius_squared = 100.0f;
	particles.origin = get_world_pos();
	particles.radius_squared = 100.0f;
	particles.update(server);
	radius_squared = particles.radius_squared;
}

void actor_gibs_e::spawn()
{
	switch (type) {
	case 0:
		emit_drops();
		break;
	case 1:
		emit_chunks();
		break;
	case 2:
		emit_chunks();
		break;
	}
	if (!unlimited)
		number_of_uses--;
	if (!unlimited && number_of_uses <= 0)
		used_up = true;
	delay_left = delay;
}

void actor_gibs_e::draw(const vec3_t &camera)
{
	actor_mover_e::draw(camera);
	set_transforms_dirty();
	if (!rend_sphere_visible(center, (float)sqrt(radius_squared))) {
		visible = false;
		return;
	}
	visible = true;
	particles.draw(camera, true);
}

void actor_gibs_e::sub_6b5c0(const char *type_name)
{
	if (!_stricmp("chunks", type_name)) {
		type = 1;
	} else {
		if (!_stricmp("duke", type_name)) {
			type = 2;
		}
	}
}

void actor_gibs_e::random_position(vec3_t *position)
{
	vec3_t corner;
	corner[0] = space[0] * -0.5f;
	int x = (int)(space[0] * 100.0f + 2.0f);
	corner[1] = space[1] * -0.5f;
	int y = (int)(space[1] * 100.0f + 2.0f);
	corner[2] = space[2] * -0.5f;
	int z = (int)(space[2] * 100.0f + 2.0f);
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
	space_matrix.mult_point(position);
}

void actor_gibs_e::place_puddle()
{
	const char *script = puss ? "scripts/explosions/decal_puss_puddle.sc" : "scripts/explosions/decal_gib_puddle.sc";
	tmatcher_t match;
	decal_params_t params;
	game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
	match.reset_rules(false);
	match.deny_superset(0x100, 0x10000, false);
	match.deny_superset(0x100, 0x20000, false);
	match.accept_superset(0x100, 0, true);
	match.deny_ptr(this);
	decal_place(server, get_world_pos(), game_module->sub_e7870(server, get_world_pos(), vec3_t(0.0f, 0.0f, 0.0f), 50.0f, 0, &match), &match, script, &params, 0, -1.0f);
}

// The linker folded this copy with actor_mover_e::sub_3e3e0 (0x3e3e0).
skmod_model_t *actor_gibs_e::load_model(const char *shader, const char *path)
{
	return skmod_alloc(path, &shader, 1);
}

void actor_gibs_e::get_position(vec3_t *position)
{
	set_transforms_dirty();
	*position = get_world_pos();
}

void actor_gibs_e::get_radius(float *radius)
{
	*radius = (float)sqrt(radius_squared);
}

void actor_gibs_e::vf_101(int type, float damage, const damage_source_t *source)
{
	if (source->blast) {
		vec3_t from = source->pos;
		float reach = source->radius * source->radius;
		for (psys_debris_t *d = particles.first_debris; d; d = d->next) {
			if (d->position.dist_squared(from) <= reach) {
				vec3_t dir = d->position - from;
				dir *= (source->radius - d->position.dist(from)) * 0.2f;
				d->velocity = dir;
				d->gravity = use_gravity;
				d->collision = 4;
				d->trail_time = 0.0f;
				d->decal_count = 0;
				d->trail = 1;
			}
		}
	}
}
