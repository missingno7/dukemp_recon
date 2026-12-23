// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/explo_effect1_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/map_settings_e.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include <stdlib.h>
#include <math.h>

const char *classname_explo_effect1 = "explo_effect1";

explo_effect1_e::explo_effect1_e()
{
	mass.physics = 0;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	storeable_state = 0;
	particles = 0;
	max_particles = 0;
	used = 0;
	first = 0;
	unused = 0;
	count = 0;
	int i;
	for (i = 0; i < EFFECT_LAYER_COUNT; i++)
		layers[i].shader = 0;
	gravity_scale = 1.0f;
	gravity.set(0.0f, -800.0f, 0.0f);
	max_fall_speed = -900.0f;
	finished = false;
	for (i = 0; i < 10; i++)
		events[i].used = false;
	frame_time = 0.0f;
	flash_active = false;
	sparks_allowed = true;
	scale = 1.0f;
}

explo_effect1_e::~explo_effect1_e()
{
	if (particles)
		delete[] particles;
}

void explo_effect1_e::destroy()
{
	entity_t::destroy();
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	for (int i = 0; i < EFFECT_LAYER_COUNT; i++) {
		if (layers[i].shader) {
			ci_dec_refs(layers[i].shader);
			layers[i].shader = 0;
		}
	}
}

void explo_effect1_e::init()
{
	object_e::init();
	max_particles = 400;
	particles = new effect_particle_t[max_particles];
	map_settings_e *settings = game_module->sub_e7020(server);
	if (settings)
		gravity_scale = settings->gravity_scale * 0.01f;
	gravity *= gravity_scale;
	float speed = max_fall_speed;
	max_fall_speed = speed * gravity_scale;
	def_pool_t *pool = game_module->sub_e6d10(DEF_EFFECTS);
	if (!pool) {
		finished = true;
		return;
	}
	def_obj_t *def = pool->find("explo1_desc", -1);
	if (!def) {
		finished = true;
		return;
	}
	flash_shader = mm_precache(def->get_value("flash_shader", -1));
	layers[EFFECT_LAYER_SPHERE].shader = mm_precache(def->get_value("sphere_shader", -1));
	layers[EFFECT_LAYER_TENDRIL].shader = mm_precache(def->get_value("tendril_shader", -1));
	layers[EFFECT_LAYER_RING].shader = mm_precache(def->get_value("ring_shader", -1));
	layers[EFFECT_LAYER_SPARK].shader = mm_precache(def->get_value("spark_shader", -1));
	object_e *view = wm_get_object ? (object_e *)wm_get_object(0) : 0;
	if (view) {
		// The layers lie behind each other as seen by the player.
		vec3_t d = get_world_pos();
		d -= view->get_world_pos();
		d.normalize();
		d *= -20.0f;
		d += get_world_pos();
		layers[EFFECT_LAYER_SPHERE].position = d;
		d = get_world_pos();
		d -= view->get_world_pos();
		d.normalize();
		d *= -10.0f;
		d += get_world_pos();
		layers[EFFECT_LAYER_TENDRIL].position = d;
		d = get_world_pos();
		d -= view->get_world_pos();
		d.normalize();
		d *= 30.0f;
		d += get_world_pos();
		layers[EFFECT_LAYER_RING].position = d;
		d = get_world_pos();
		d -= view->get_world_pos();
		d.normalize();
		d *= 10.0f;
		d += get_world_pos();
		layers[EFFECT_LAYER_SPARK].position = d;
	}
	flash_active_time = def->get_real("flash_active_time", -1);
	flash_scale = def->get_real("flash_scale", -1);
	sphere_particle_time_min = def->get_real("sphere_particle_time_min", -1);
	sphere_particle_time_max = def->get_real("sphere_particle_time_max", -1);
	sphere_particle_scale = def->get_real("sphere_particle_scale", -1);
	sphere_particles = def->get_int("sphere_particles", -1);
	sphere_radius_start = def->get_real("sphere_radius_start", -1) * scale;
	sphere_expand_speed_min = def->get_real("sphere_expand_speed_min", -1) * scale;
	sphere_expand_speed_max = def->get_real("sphere_expand_speed_max", -1) * scale;
	sphere_rotate_speed = def->get_real("sphere_rotate_speed", -1);
	tendril_active_time = def->get_real("tendril_active_time", -1);
	tendril_particle_scale = def->get_real("tendril_particle_scale", -1) * scale;
	tendril_stem_form_time = def->get_real("tendril_stem_form_time", -1);
	tendril_stems = def->get_int("tendril_stems", -1);
	ring_active_time = def->get_real("ring_active_time", -1);
	ring_particle_scale = def->get_real("ring_particle_scale", -1) * scale;
	ring_particles = def->get_int("ring_particles", -1);
	ring_expand_speed = def->get_real("ring_expand_speed", -1);
	ring_radius_start_min = def->get_real("ring_radius_start_min", -1) * scale;
	ring_radius_start_max = def->get_real("ring_radius_start_max", -1) * scale;
	ring_rotate_speed = def->get_real("ring_rotate_speed", -1);
	spark_repeat_rand_time = def->get_real("spark_repeat_rand_time", -1);
	add_event(5.0f, EFFECT_EVENT_END);
	if (def->get_bool("flash_enable", -1) == true)
		add_event(def->get_real("flash_start_time", -1), EFFECT_EVENT_FLASH);
	if (def->get_bool("sphere_enable", -1) == true)
		add_event(def->get_real("sphere_start_time", -1), EFFECT_EVENT_SPHERE);
	if (def->get_bool("tendril_enable", -1) == true)
		add_event(def->get_real("tendril_start_time", -1), EFFECT_EVENT_TENDRILS);
	if (def->get_bool("ring_enable", -1) == true)
		add_event(def->get_real("ring_start_time", -1), EFFECT_EVENT_RING);
	int range = (int)(def->get_real("spark_first_rand_time", -1) * 100.0f);
	if (def->get_bool("spark_enable", -1) == true)
		add_event((rand() % range) * 0.01f, EFFECT_EVENT_SPARK);
	add_event(def->get_real("spark_end_allow_time", -1), EFFECT_EVENT_SPARKS_END);
	init_flash();
	find_surface();
}

void explo_effect1_e::init_flash()
{
	flash_time = flash_active_time;
	flash_shader_time = 0.0f;
	flash_fade_time = flash_time * 0.5f;
	flash_alpha = 1.0f;
	flash_additive = 2;
	flash_fade = 1.0f / flash_fade_time;
	flash_position = get_world_pos();
	flash_size = flash_scale * scale;
	texcoords[0].set(0.0f, 0.0f);
	texcoords[1].set(1.0f, 0.0f);
	texcoords[2].set(0.0f, 1.0f);
	texcoords[3].set(1.0f, 0.0f);
	texcoords[4].set(1.0f, 1.0f);
	texcoords[5].set(0.0f, 1.0f);
}

void explo_effect1_e::add_sphere()
{
	int n = (int)(game_module->sub_e7f40() * sphere_particles);
	float size = sphere_particle_scale;
	int life_range = (int)((sphere_particle_time_max - sphere_particle_time_min) * 100.0f);
	float min_life = sphere_particle_time_min;
	float radius = sphere_radius_start;
	int speed_range = (int)((sphere_expand_speed_max - sphere_expand_speed_min) * 100.0f);
	float spin = sphere_rotate_speed;
	if (speed_range <= 0)
		speed_range = 1;
	if (life_range <= 0)
		life_range = 1;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t velocity = mass.position_velocity;
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < n; i++) {
		effect_particle_t *p = add_particle(EFFECT_LAYER_SPHERE);
		if (!p)
			break;
		place_on_sphere(&p->pos, &p->velocity, radius);
		p->pos += pos;
		p->velocity *= (rand() % speed_range) * 0.1f + sphere_expand_speed_min;
		if (on_surface == true)
			p->velocity[1] += 50.0f;
		p->velocity += velocity;
		float life = (rand() % life_range) * 0.1f + min_life;
		p->shrink = 0.0f;
		p->gravity = false;
		p->additive = 0;
		p->alpha = 1.0f;
		p->collision = EFFECT_COLLIDE_NONE;
		p->trail_state = 0;
		p->size = size;
		p->spin = spin;
		p->life = life;
		p->fade = 1.0f / life;
	}
}

void explo_effect1_e::add_tendrils()
{
	int n = (int)(game_module->sub_e7f40() * tendril_stems);
	float size = tendril_particle_scale;
	float life = tendril_stem_form_time;
	float now = server->loc_time;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t velocity = mass.position_velocity;
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < n; i++) {
		effect_particle_t *p = add_particle(EFFECT_LAYER_SPHERE);
		if (!p)
			break;
		if (on_surface == true)
			place_on_hemisphere(&p->pos, &p->velocity, 10.0f);
		else
			place_on_sphere(&p->pos, &p->velocity, 10.0f);
		p->velocity += velocity;
		p->velocity *= 600.0f;
		p->pos += pos;
		p->life = life;
		p->size = size;
		p->shrink = size / life * 0.9f;
		p->gravity = true;
		p->additive = 0;
		p->alpha = 0.0f;
		p->fade = 0.0f;
		p->collision = EFFECT_COLLIDE_NONE;
		p->trail_state = 1;
		p->trail_time = now + 0.05f;
		p->trail_position = p->pos;
		p->trail = 1;
		p->spin = 0.0f;
	}
}

void explo_effect1_e::add_ring()
{
	int n = (int)(game_module->sub_e7f40() * ring_particles);
	float life = ring_active_time;
	float size = ring_particle_scale;
	float speed = ring_expand_speed;
	float min_radius = ring_radius_start_min;
	float max_radius = ring_radius_start_max;
	float spin = ring_rotate_speed;
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t velocity = mass.position_velocity;
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < n; i++) {
		effect_particle_t *p = add_particle(EFFECT_LAYER_SPHERE);
		if (!p)
			break;
		place_on_ring(&p->pos, &p->velocity, min_radius, max_radius);
		p->pos.rotate(surface_rotation);
		p->pos += pos;
		p->velocity.rotate(surface_rotation);
		p->velocity *= speed;
		p->velocity += velocity;
		p->life = life;
		p->size = size;
		p->shrink = 0.0f;
		p->gravity = false;
		p->additive = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f / life;
		p->collision = EFFECT_COLLIDE_NONE;
		p->trail_state = 0;
		p->spin = spin;
	}
}

void explo_effect1_e::add_spark()
{
	vec3_t pos(0.0f, 0.0f, 0.0f);
	vec3_t velocity = mass.position_velocity;
	update_transforms();
	mass.axial.matrix.mult_point(&pos);
	for (int i = 0; i < 1; i++) {
		effect_particle_t *p = add_particle(EFFECT_LAYER_SPARK);
		if (!p)
			break;
		if (on_surface == true)
			place_on_hemisphere(&p->pos, &p->velocity, 5.0f);
		else
			place_on_sphere(&p->pos, &p->velocity, 5.0f);
		p->pos += pos;
		p->velocity *= 250.0f;
		p->velocity += velocity;
		p->life = 0.5f;
		p->size = 1.0f;
		p->shrink = 0.0f;
		p->gravity = false;
		p->additive = 1;
		p->alpha = 1.0f;
		p->fade = 2.0f;
		p->collision = EFFECT_COLLIDE_NONE;
		p->trail_state = 0;
		p->trail = 2;
		p->spin = 0.0f;
	}
}

// Rotation around the vertical axis as vec3_t::rotate_yaw, but the new z has a name; helper and its form are ours (0xd0270 needs the extra conversion).
static inline void turn_yaw(vec3_t *v, float yaw)
{
	float s = t_sin_r(DEG2RAD(yaw));
	float c = t_cos_r(DEG2RAD(yaw));
	float x = (*v)[0];
	(*v)[0] = x * c - s * (*v)[2];
	float z = (*v)[2] * c + x * s;
	(*v)[2] = z;
}

void explo_effect1_e::place_on_sphere(vec3_t *position, vec3_t *direction, float radius)
{
	float r = (rand() % 101) * 0.01f;
	float yaw = r * 360.0f;
	vec3_t rotation(0.0f, 0.0f, (float)(rand() % 360));
	direction->set(0.0f, 0.0f, 1.0f);
	turn_yaw(direction, yaw);
	direction->rotate(rotation);
	*position = *direction * radius;
}

void explo_effect1_e::place_on_hemisphere(vec3_t *position, vec3_t *direction, float radius)
{
	float r = (rand() % 101) * 0.01f;
	float yaw = r * 100.0f;
	vec3_t rotation(0.0f, 0.0f, (float)(rand() % 360));
	direction->set(0.0f, 0.0f, 1.0f);
	turn_yaw(direction, yaw);
	direction->rotate(rotation);
	rotation.set(90.0f, 0.0f, 0.0f);
	direction->rotate(rotation);
	*position = *direction * radius;
}

void explo_effect1_e::place_on_ring(vec3_t *position, vec3_t *direction, float min_radius, float max_radius)
{
	float r = (rand() % 101) * 0.01f;
	float angle = r * 360.0f;
	direction->set(0.0f, 1.0f, 0.0f);
	direction->rotate(vec3_t(0.0f, 0.0f, angle));
	min_radius += (rand() % (int)((max_radius - min_radius) * 100.0f)) * 0.01f;
	*position = *direction * min_radius;
}

void explo_effect1_e::handler()
{
	object_e::handler();
	frame_time = server->loc_tdelta;
	run_events();
	move_particles();
	float shader_time = flash_shader_time;
	flash_shader_time = shader_time + frame_time;
	if (flash_time > 0.0f)
		flash_time -= frame_time;
	else
		flash_active = false;
	if (flash_time <= flash_fade_time)
		flash_alpha -= flash_fade * frame_time * 2.0f;
	if (finished == true && !replicated)
		srv_kill(server, this);
}

void explo_effect1_e::draw(const vec3_t &camera)
{
	entity_t::draw(camera);
	draw_particles();
	if (flash_active == true) {
		draw_flash();
	}
}

// Flash: a square that faces the camera
void explo_effect1_e::draw_flash()
{
	axial_t axial;
	unsigned long color;
	if (flash_time <= flash_fade_time) {
		if (flash_alpha < 0.0f)
			flash_alpha = 0.0f;
		if (flash_alpha > 1.0f)
			flash_alpha = 1.0f;
		if (flash_additive) {
			int c = (int)(flash_alpha * 255.0f);
			color = (((((0xffffffff << 8) | c) << 8) | c) << 8) | c;
		} else
			color = ((int)(flash_alpha * 255.0f) << 24) | 0xffffff;
	} else
		color = 0xffffffff;
	float s = flash_size;
	colors[0] = color;
	colors[1] = color;
	colors[2] = color;
	colors[3] = color;
	colors[4] = color;
	colors[5] = color;
	vertices[0][0] = -s;
	vertices[0][1] = s;
	vertices[0][2] = 0.0f;
	vertices[1][0] = s;
	vertices[1][1] = s;
	vertices[1][2] = 0.0f;
	vertices[2][0] = -s;
	vertices[2][1] = -s;
	vertices[2][2] = 0.0f;
	vertices[3][0] = s;
	vertices[3][1] = s;
	vertices[3][2] = 0.0f;
	vertices[4][0] = s;
	vertices[4][1] = -s;
	vertices[4][2] = 0.0f;
	vertices[5][0] = -s;
	vertices[5][1] = -s;
	vertices[5][2] = 0.0f;
	c_item_t *item = flash_shader;
	if (item) {
		axial.unify();
		axial.translate(get_world_pos());
		vec3_t camera;
		rend_get_camera(&camera);
		vec3_t ypr;
		ypr = get_world_pos() - camera;
		cartes_2_ypr(&ypr, ypr);
		axial.rotate(ypr);
		rend_push_mult(&axial.matrix, &axial.inverse);
		vec3_t up(0.0f, 30.0f, 0.0f);
		vec3_t *v = vertices;
		unsigned long *c = colors;
		vec2_t *t = texcoords;
		rend_cache_render(0x45, 1, 2, flash_shader_time, G_TRIANGLE_LIST, item, 6, 0, &v, &c, &t, 0, 0, 0, &up, 50.0f, 0);
		rend_pop();
	}
}

// Copies in front of the particle that live for one frame
void explo_effect1_e::move_particles()
{
	float now = get_time();
	float dt = get_tdelta();
	effect_particle_t *p = first;
	effect_particle_t *prev = 0;
	while (p) {
		p->life -= dt;
		if (p->life <= 0.0f) {
			effect_particle_t *next = p->next;
			remove_particle(p);
			p = next;
			if (prev)
				prev->next = p;
		} else {
			switch (p->trail) {
			case 1:
				if (p->trail_state > 0 && now >= p->trail_time)
					add_trail(p);
				break;
			}
			if (p->gravity == true)
				apply_gravity(&p->velocity);
			switch (p->collision) {
			case EFFECT_COLLIDE_STOP:
				collide_stop(p);
				break;
			case EFFECT_COLLIDE_BOUNCE:
				collide_bounce(p);
				break;
			case EFFECT_COLLIDE_GROUND:
				collide_ground(p);
				break;
			}
			p->pos += p->velocity * dt;
			p->size -= p->shrink * dt;
			p->rotation = (float)fmod(p->spin * dt + p->rotation, 360.0);
			p->alpha -= p->fade * dt;
			if (p->alpha < 0.0f)
				p->alpha = 0.0f;
			if (p->alpha > 1.0f)
				p->alpha = 1.0f;
			unsigned long color;
			if (p->additive) {
				int c = (int)(p->alpha * 255.0f);
				color = (((((0xffffffff << 8) | c) << 8) | c) << 8) | c;
			} else
				color = ((int)(p->alpha * 255.0f) << 24) | 0xffffff;
			p->color = color;
			switch (p->trail) {
			case 2:
				add_ghosts(p);
				break;
			}
			prev = p;
			p = p->next;
		}
	}
}

void explo_effect1_e::add_ghosts(effect_particle_t *p)
{
	if (p->trail_state == 0) {
		vec3_t position = p->pos;
		vec3_t step = p->velocity * 0.007f;
		int additive = p->additive;
		float size = p->size;
		float alpha = p->alpha;
		float spin = p->spin;
		unsigned long color = p->color;
		for (int i = 0; i < (int)(game_module->sub_e7f40() * 6.0f); i++) {
			position += step;
			effect_particle_t *q = add_particle(EFFECT_LAYER_SPARK);
			if (!q)
				break;
			q->pos = position;
			q->velocity.set(0.0f, 0.0f, 0.0f);
			q->life = 0.0001f;
			q->shrink = 0.0f;
			q->gravity = false;
			q->additive = additive;
			q->alpha = alpha;
			q->fade = 0.0f;
			q->collision = EFFECT_COLLIDE_NONE;
			q->trail_state = 1;
			q->spin = spin;
			q->color = color;
			q->size = size;
		}
	}
}

// Fills the way since the last call with smoke.
void explo_effect1_e::add_trail(effect_particle_t *p)
{
	if (game_module->sub_e8030() >= 2)
		p->trail_time += 0.1f;
	else if (game_module->sub_e8030() >= 1)
		p->trail_time += 0.2f;
	else
		p->trail_time += 0.3f;
	vec3_t step = p->pos - p->trail_position;
	float length = step.length();
	vec3_t position = p->trail_position;
	float spin = p->spin;
	int n = 1 - (int)((p->size > 0.5f ? -0.2f : -0.4f) * length);
	length /= n;
	step.normalize();
	step *= length;
	for (int i = 0; i < n; i++) {
		effect_particle_t *q = add_particle(EFFECT_LAYER_SPHERE);
		if (q) {
			vec3_t offset;
			offset.set((rand() % 300) * 0.01f, (rand() % 300) * 0.01f, (rand() % 300) * 0.01f);
			q->pos = position + offset;
			q->velocity = p->velocity * 0.05f;
			q->life = tendril_active_time;
			q->shrink = 0.0f;
			q->gravity = false;
			q->additive = 0;
			q->alpha = 1.0f;
			q->fade = 1.0f / q->life;
			q->collision = EFFECT_COLLIDE_NONE;
			q->trail_state = 0;
			q->spin = spin;
			q->size = p->size;
			q->color = 0xffffffff;
		}
		position += step;
	}
	p->trail_position = p->pos;
}

static int compare_depth(const void *a, const void *b);

void explo_effect1_e::draw_particles()
{
	vec3_t position(0.0f, 0.0f, 0.0f);
	int i;
	for (i = 0; i < EFFECT_LAYER_COUNT; i++)
		layers[i].count = 0;
	effect_particle_t *p = first;
	matrix_t matrix = *rend_camera_matrix();
	while (p) {
		effect_layer_t *layer = &layers[p->layer];
		if (layer->count < 398) {
			mult_point_matrix_z(&p->depth, &p->pos, &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			layer->sprites[layer->count] = p;
			layer->count++;
		}
		p = p->next;
	}
	for (i = 0; i < EFFECT_LAYER_COUNT; i++) {
		effect_layer_t *layer = &layers[i];
		if (layer->shader && layer->count > 0) {
			qsort(layer->sprites, layer->count, sizeof(sprite_t *), compare_depth);
			sprite_t **sprites = layer->sprites;
			int last = layer->count - 1;
			for (int j = 0; j < last; j++)
				sprites[j]->next_sprite = sprites[j + 1];
			rend_push();
			rend_identity();
			position = layer->position;
			rend_sprite(layer->shader, position, 255.0f, layer->count, layer->sprites[0], 0.2f, 0.2f, true, -1.0f);
			rend_pop();
		}
	}
}

// The farthest particle first
static int compare_depth(const void *a, const void *b)
{
	return (int)((*(effect_particle_t **)b)->depth - (*(effect_particle_t **)a)->depth);
}

void explo_effect1_e::apply_gravity(vec3_t *velocity)
{
	*velocity += gravity * frame_time;
	if ((*velocity)[1] < max_fall_speed)
		(*velocity)[1] = max_fall_speed;
}

void explo_effect1_e::collide_stop(effect_particle_t *p)
{
	if (p) {
		vec3_t start = p->pos;
		vec3_t end = start + p->velocity * frame_time;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &mass.stop_matcher, &mass.coll_matcher) == true) {
			p->velocity.set(0.0f, 0.0f, 0.0f);
			p->gravity = false;
			p->collision = EFFECT_COLLIDE_NONE;
		}
	}
}

void explo_effect1_e::collide_bounce(effect_particle_t *p)
{
	if (p) {
		vec3_t start = p->pos;
		vec3_t end = start + p->velocity * frame_time;
		vec3_t hit;
		if (phys_ray_collide(server, start, end, &hit, &mass.stop_matcher, &mass.coll_matcher)) {
			vec3_t normal;
			game_module->sub_e7780(this, &normal);
			vec3_t v = p->velocity;
			float d = vec3_dot(normal, v * -1.0f);
			p->velocity = normal * 2.0f * d + v;
			if (p->velocity.length() > 200.0f)
				p->velocity *= 0.6f;
			else
				p->velocity *= 0.45f;
			if (p->velocity.length() < 50.0f) {
				p->velocity.set(0.0f, 0.0f, 0.0f);
				p->gravity = false;
				p->collision = EFFECT_COLLIDE_NONE;
			}
		}
	}
}

void explo_effect1_e::collide_ground(effect_particle_t *p)
{
	if (p) {
		if (p->ground_state == 1) {
			vec3_t start = p->pos;
			vec3_t hit;
			vec3_t end(start[0], start[1] - 400.0f, start[2]);
			if (!phys_ray_collide(server, start, end, &hit, &mass.stop_matcher, &mass.coll_matcher)) {
				p->ground = end[1];
				p->ground_state = 2;
			} else {
				p->ground = hit[1];
				p->ground_state = 0;
			}
		}
		if (p->pos[1] <= p->ground) {
			p->life = 0.0f;
			p->velocity.set(0.0f, 0.0f, 0.0f);
			p->gravity = false;
			p->collision = EFFECT_COLLIDE_NONE;
		}
	}
}

effect_particle_t *explo_effect1_e::add_particle(int layer)
{
	if (layer >= 0 && layer < EFFECT_LAYER_COUNT) {
		effect_particle_t *p = unused;
		if (p) {
			unused = p->next;
		} else {
			if (used >= max_particles)
				return 0;
			p = &particles[used++];
		}
		if (p) {
			p->next = first;
			p->layer = layer;
			first = p;
			count++;
			return p;
		}
	}
	return 0;
}

void explo_effect1_e::remove_particle(effect_particle_t *p)
{
	if (p) {
		if (p == first)
			first = p->next;
		p->next = unused;
		unused = p;
		count--;
	}
}

void explo_effect1_e::add_event(float time, int type)
{
	int i = find_free_event();
	if (i != -1) {
		events[i].used = true;
		events[i].time = time;
		events[i].type = type;
	}
}

int explo_effect1_e::find_free_event()
{
	for (int i = 0; i < 10; i++) {
		if (!events[i].used)
			return i;
	}
	return -1;
}

void explo_effect1_e::run_events()
{
	float dt = server->loc_tdelta;
	for (int i = 0; i < 10; i++) {
		if (events[i].used) {
			events[i].time -= dt;
			if (events[i].time > 0.0f)
				continue;
			events[i].used = false;
			start_event(events[i].type);
		}
	}
}

void explo_effect1_e::start_event(int type)
{
	switch (type) {
	case EFFECT_EVENT_END:
		finished = true;
		break;
	case EFFECT_EVENT_FLASH:
		flash_active = true;
		break;
	case EFFECT_EVENT_SPHERE:
		add_sphere();
		break;
	case EFFECT_EVENT_TENDRILS:
		add_tendrils();
		break;
	case EFFECT_EVENT_RING:
		add_ring();
		break;
	case EFFECT_EVENT_SPARK:
		if (sparks_allowed == true) {
			add_spark();
			int range = (int)(spark_repeat_rand_time * 100.0f);
			add_event((rand() % range) * 0.01f, EFFECT_EVENT_SPARK);
		}
		break;
	case EFFECT_EVENT_SPARKS_END:
		sparks_allowed = false;
		break;
	}
}

// Looks for walls near the explosion; their mean normal gives the plane of the ring.
void explo_effect1_e::find_surface()
{
	tmatcher_t stop_matcher;
	stop_matcher.reset_rules(false);
	stop_matcher.accept_superset(0x100, 0, true);
	stop_matcher.deny_ptr(this);
	tmatcher_t coll_matcher;
	coll_matcher.reset_rules(false);
	coll_matcher.deny_ptr(this);
	vec3_t start, end, hit, normal, direction, sum;
	start = get_world_pos();
	object_e *object = 0;
	int n = 0;
	float distance = 50.0f;
	sum.set(0.0f, 0.0f, 0.0f);
#define TRY_DIRECTION(x, y, z) \
	direction.set(x, y, z); \
	end = start + direction * distance; \
	if (phys_ray_collide(server, start, end, &hit, &stop_matcher, &coll_matcher)) { \
		const vdatalist_t *list = phys_collide_history(server); \
		const vdatalist_t::node_t *node = list->get_first(); \
		if (node != 0) { \
			const colldesc_t *desc = (const colldesc_t *)vdatalist_t::get_data(node); \
			if (desc != 0) \
				{ \
				entity_t *entity = desc->entity; \
				object = (object_e *)entity; \
			} \
			if (object != 0) { \
				game_module->sub_e7780(object, &normal); \
				sum += normal; \
				n++; \
			} \
		} \
	}
	TRY_DIRECTION(0.0f, -1.0f, 0.0f)
	TRY_DIRECTION(-1.0f, 0.0f, 0.0f)
	TRY_DIRECTION(1.0f, 0.0f, 0.0f)
	TRY_DIRECTION(0.0f, 0.0f, 1.0f)
	TRY_DIRECTION(0.0f, 0.0f, -1.0f)
	TRY_DIRECTION(0.0f, 1.0f, 0.0f)
	if (n > 0) {
		sum = sum / (float)n;
		cartes_2_ypr(&surface_rotation, sum);
		on_surface = true;
	} else {
		surface_rotation.set((float)(rand() % 360), (float)(rand() % 360), 0.0f);
		on_surface = false;
	}
}
