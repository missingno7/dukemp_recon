// Names: see the header.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "game/particles_class.h"
#include "game/gen/particles_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_types.h"
#include "p3/p3_color.h"
#include "p3/p3_collide.h"
#include "p3/p3_render.h"
#include "p3/if_rend.h"
#include "p3/p3_system.h"
#include <stddef.h>
#include <malloc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>


static const float def_x_scale = 0.2f;
static const float def_y_scale = 0.2f;
static const bool def_start_active = true;
static const bool def_face_velocity = false;
static const bool def_collide = false;
static const float def_radius = 10.0f;
static const float def_rate_min = 5.0f;
static const float def_rate_max = -1.0f;
static const int def_spawn_min = 1;
static const int def_spawn_max = -1;
static const float def_life_span_min = 3.0f;
static const float def_life_span_max = -1.0f;
static const float def_velocity_cone = 45.0f;
static const float def_velocity_min = 10.0f;
static const float def_velocity_max = 0.0f;
static const float def_velocity_cap = 0.0f;
static const int def_rotation_min = 0;
static const int def_rotation_max = -1;
static const int def_spin_min = 0;
static const int def_spin_max = 0;
static const int def_scale_min = 100;
static const int def_scale_max = -1;
static const int def_alpha_min = 100;
static const int def_alpha_max = -1;
static const int def_alpha_type = 0;
static const float def_weight = 0.05f;
static const char *enum_alpha_type[] = { "Alpha (===A)", (const char *)0, "Color (RGB=)", (const char *)1, "Both  (RGBA)", (const char *)2, 0 };
static const char *def_scale_delta_graph = "0";
static const char *def_alpha_delta_graph = "0";
static vec3_t def_dims(0.0f, 0.0f, 0.0f);
static vec3_t def_acc_low(0.0f, 0.0f, 0.0f);
static vec3_t def_acc_max(0.0f, 0.0f, 0.0f);
static vec3_t def_velocity_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_color1(255.0f, 255.0f, 255.0f);
static vec3_t def_color2(255.0f, 255.0f, 255.0f);
static vec3_t def_bounds(0.0f, 0.0f, 0.0f);

evalue_def_t particles_e::evd_start_active = { &particle_e::evd_max_particles, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(particles_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particles_e::evd_x_scale = { &particles_e::evd_start_active, "x_scale", 0, &def_x_scale, ET_REAL, 0x8, 4, -1, offsetof(particles_e, x_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_y_scale = { &particles_e::evd_x_scale, "y_scale", 0, &def_y_scale, ET_REAL, 0x8, 4, -1, offsetof(particles_e, y_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_face_velocity = { &particles_e::evd_y_scale, "face_velocity", 0, &def_face_velocity, ET_BOOL, 0x0, 1, -1, offsetof(particles_e, face_velocity), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particles_e::evd_collide = { &particles_e::evd_face_velocity, "collide", 0, &def_collide, ET_BOOL, 0x0, 1, -1, offsetof(particles_e, collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particles_e::evd_radius = { &particles_e::evd_collide, "radius", 0, &def_radius, ET_REAL, 0x10, 4, -1, offsetof(particles_e, radius), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_dimensions = { &particles_e::evd_radius, "dimensions", 0, &def_dims, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, mass.dimensions), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_rate_min = { &particles_e::evd_dimensions, "rate_min", 0, &def_rate_min, ET_REAL, 0x0, 4, -1, offsetof(particles_e, rate_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_rate_max = { &particles_e::evd_rate_min, "rate_max", 0, &def_rate_max, ET_REAL, 0x0, 4, -1, offsetof(particles_e, rate_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_spawn_min = { &particles_e::evd_rate_max, "spawn_min", 0, &def_spawn_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, spawn_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_spawn_max = { &particles_e::evd_spawn_min, "spawn_max", 0, &def_spawn_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, spawn_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_life_span_min = { &particles_e::evd_spawn_max, "life_span_min", 0, &def_life_span_min, ET_REAL, 0x0, 4, -1, offsetof(particles_e, life_span_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_life_span_max = { &particles_e::evd_life_span_min, "life_span_max", 0, &def_life_span_max, ET_REAL, 0x0, 4, -1, offsetof(particles_e, life_span_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_acceleration_min = { &particles_e::evd_life_span_max, "acceleration_min", 0, &def_acc_low, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, acceleration_min), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_acceleration_max = { &particles_e::evd_acceleration_min, "acceleration_max", 0, &def_acc_max, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, acceleration_max), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_velocity_dir = { &particles_e::evd_acceleration_max, "velocity_dir", 0, &def_velocity_dir, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(particles_e, velocity_dir), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_velocity_cone = { &particles_e::evd_velocity_dir, "velocity_cone", 0, &def_velocity_cone, ET_REAL, 0x0, 4, -1, offsetof(particles_e, velocity_cone), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_velocity_min = { &particles_e::evd_velocity_cone, "velocity_min", 0, &def_velocity_min, ET_REAL, 0x0, 4, -1, offsetof(particles_e, velocity_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_velocity_max = { &particles_e::evd_velocity_min, "velocity_max", 0, &def_velocity_max, ET_REAL, 0x0, 4, -1, offsetof(particles_e, velocity_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_velocity_cap = { &particles_e::evd_velocity_max, "velocity_cap", 0, &def_velocity_cap, ET_REAL, 0x0, 4, -1, offsetof(particles_e, velocity_cap), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_rotation_min = { &particles_e::evd_velocity_cap, "rotation_min", 0, &def_rotation_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, rotation_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_rotation_max = { &particles_e::evd_rotation_min, "rotation_max", 0, &def_rotation_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, rotation_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_spin_min = { &particles_e::evd_rotation_max, "spin_min", 0, &def_spin_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, spin_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_spin_max = { &particles_e::evd_spin_min, "spin_max", 0, &def_spin_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, spin_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_scale_min = { &particles_e::evd_spin_max, "scale_min", 0, &def_scale_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, scale_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_scale_max = { &particles_e::evd_scale_min, "scale_max", 0, &def_scale_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, scale_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_scale_delta_graph = { &particles_e::evd_scale_max, "scale_delta_graph", 0, def_scale_delta_graph, ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(particles_e, scale_delta_graph), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t particles_e::evd_alpha_min = { &particles_e::evd_scale_delta_graph, "alpha_min", 0, &def_alpha_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, alpha_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_alpha_max = { &particles_e::evd_alpha_min, "alpha_max", 0, &def_alpha_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, alpha_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_alpha_delta_graph = { &particles_e::evd_alpha_max, "alpha_delta_graph", 0, def_alpha_delta_graph, ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(particles_e, alpha_delta_graph), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t particles_e::evd_alpha_type = { &particles_e::evd_alpha_delta_graph, "alpha_type", 0, &def_alpha_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(particles_e, alpha_type), -1, -1, 0, ME_INT, (void *)enum_alpha_type };
evalue_def_t particles_e::evd_color_min = { &particles_e::evd_alpha_type, "color_min", 0, &def_color1, ET_COLOR, 0x0, 16, -1, offsetof(particles_e, color_min), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_color_max = { &particles_e::evd_color_min, "color_max", 0, &def_color2, ET_COLOR, 0x0, 16, -1, offsetof(particles_e, color_max), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_weight = { &particles_e::evd_color_max, "weight", 0, &def_weight, ET_REAL, 0x0, 4, -1, offsetof(particles_e, mass.weight), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_bounds = { &particles_e::evd_weight, "bounds", 0, &def_bounds, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, bounds), -1, -1, 0, ME_POINT, 0 };

particles_e::particles_e()
{
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	rate_scale.assign(PA_input);
	rate_scale.set_type(PT_analog);
	rate_scale.value = 100;
	regp(&rate_scale, "rate_scale");
	on_spawn.assign(PA_output);
	on_spawn.set_type(PT_analog);
	on_spawn.value = 0;
	regp(&on_spawn, "on_spawn");
	start_active = def_start_active;
	face_velocity = def_face_velocity;
	collide = def_collide;
	radius = def_radius;
	rate_min = def_rate_min;
	rate_max = def_rate_max;
	spawn_min = def_spawn_min;
	spawn_max = def_spawn_max;
	life_span_min = def_life_span_min;
	life_span_max = def_life_span_max;
	acceleration_min = def_acc_low;
	acceleration_max = def_acc_max;
	velocity_dir = def_velocity_dir;
	velocity_cone = def_velocity_cone;
	velocity_min = def_velocity_min;
	velocity_max = def_velocity_max;
	velocity_cap = def_velocity_cap;
	rotation_min = def_rotation_min;
	rotation_max = def_rotation_max;
	spin_min = def_spin_min;
	spin_max = def_spin_max;
	scale_min = def_scale_min;
	scale_max = def_scale_max;
	scale_delta_graph.set(def_scale_delta_graph);
	alpha_min = def_alpha_min;
	alpha_max = def_alpha_max;
	alpha_delta_graph.set(def_alpha_delta_graph);
	alpha_type = def_alpha_type;
	color_min = def_color1;
	color_max = def_color2;
	mass.weight = def_weight;
	bounds = def_bounds;
	spawn_delay = 0.0f;
	scale_graph = 0;
	scale_graph_count = 0;
	alpha_graph = 0;
	alpha_graph_count = 0;
	mass.dimensions = def_dims;
	mass.physics = 0;
}

particles_e::~particles_e()
{
	mem_sys_free(scale_graph);
	mem_sys_free(alpha_graph);
}

void particles_e::init()
{
	max_particles = v_min(max_particles, (int)(v_max(life_span_min, life_span_max) * (v_max(rate_min, rate_max) * v_max(spawn_min, spawn_max))));
	particle_e::init();
	alpha_min = v_clamp(alpha_min, 0, 100);
	alpha_max = v_clamp(alpha_max, -1, 100);
	(&active)->receive(sid, uid, start_active);
	parse_graph(&scale_graph, &scale_graph_count, scale_delta_graph.get_text());
	parse_graph(&alpha_graph, &alpha_graph_count, alpha_delta_graph.get_text());
}

// Numbers in percent, separated by commas
void particles_e::parse_graph(float **graph, int *count, const char *text)
{
	int i = 0;
	char *buffer = (char *)alloca(strlen(text) + 1);
	char *token;
	strcpy(buffer, text);
	for (token = strtok(buffer, ","); token; token = strtok(0, ","))
		(*count)++;
	if (*count <= 0)
		*count = 1;
	*graph = (float *)mem_sys_alloc(*count * sizeof(float));
	memset(*graph, 0, *count * sizeof(float));
	strcpy(buffer, text);
	for (token = strtok(buffer, ","); token && i < *count; token = strtok(0, ",")) {
		(*graph)[i] = (float)v_atoi(token);
		(*graph)[i] *= 0.01f;
		i++;
	}
}

void particles_e::draw(const vec3_t &camera)
{
	if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
		particle_e::draw(camera);
	}
}

// rgb and alpha, each limited to 255. The name is ours.
inline unsigned long rgba_clamp(unsigned int r, unsigned int g, unsigned int b, unsigned int a)
{
	return __min(a, 255) << 24 | rgb_clamp(r, g, b);
}

void particles_e::vf_95(vec3_t, float dt)
{
	bool bounded = true;
	if (!(bounds.length_squared() > 0.001))
		bounded = false;
	vec3_t top, bottom;
	top[0] = -99999.0f;
	top[1] = -99999.0f;
	top[2] = -99999.0f;
	bottom[0] = 99999.0f;
	bottom[1] = 99999.0f;
	bottom[2] = 99999.0f;
	tmatcher_t matcher;
	matcher.reset_rules(false);
	matcher.accept_superset(0x100, 0, true);
	particle_t *next;
	vec3_t end;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		p->life -= dt;
		if (p->life > 0.0f) {
			if (p->acceleration[0] != 0.0f || p->acceleration[1] != 0.0f || p->acceleration[2] != 0.0f)
				p->velocity += p->acceleration * dt;
			if (velocity_cap > 0.0f && p->velocity.length() > velocity_cap) {
				p->velocity.normalize();
				p->velocity *= velocity_cap;
			}
			if (p->velocity[0] != 0.0f || p->velocity[1] != 0.0f || p->velocity[2] != 0.0f) {
				vec3_t hit;
				end = p->sprite->pos + p->velocity * dt;
				if (collide && phys_ray_collide(server, p->sprite->pos, end, &hit, &matcher, &matcher))
					end = p->sprite->pos;
				p->sprite->pos = end;
			}
			if (scale_graph_count > 1 || scale_graph[0] != 0.0f)
				p->sprite->size = graph_value(p->size, p->life_span - p->life, p->life_span, scale_graph, scale_graph_count);
			if (alpha_graph_count > 1 || alpha_graph[0] != 0.0f) {
				float alpha = graph_value(p->alpha, p->life_span - p->life, p->life_span, alpha_graph, alpha_graph_count) * 255.0f;
				alpha = v_clamp(alpha, 0.0f, 255.0f);
				if (alpha_type == 0) {
					p->sprite->color = rgba_clamp(p->sprite->color & 0xff, (p->sprite->color >> 8) & 0xff, (p->sprite->color >> 16) & 0xff, (int)alpha);
				} else if (alpha_type == 1) {
					p->sprite->color = rgba_clamp((int)alpha, (int)alpha, (int)alpha, p->sprite->color >> 24);
				} else {
					p->sprite->color = rgba_clamp((int)alpha, (int)alpha, (int)alpha, (int)alpha);
				}
			}
			if (face_velocity) {
				vec3_t v;
				mult_vector_matrixf(&v, &p->velocity, rend_camera_matrix(), 1, sizeof(vec3_t), sizeof(vec3_t));
				p->sprite->rotation = (float)(atan2(v[1], v[0]) * (180.0 / 3.1415927f)) - 90.0f;
			} else if (p->spin != 0.0f) {
				p->sprite->rotation += p->spin * dt;
			}
			if (bounded) {
				for (int i = 0; i < 3; i++) {
					float lower = bounds[i];
					lower = mass.r_position[i] - lower;
					if (p->sprite->pos[i] < lower)
						p->life = 0.0f;
					else if (p->sprite->pos[i] > mass.r_position[i] + bounds[i])
						p->life = 0.0f;
				}
			}
		}
		if (p->life <= 0.0f) {
			free_particle(p);
		} else {
			top[0] = v_max(top[0], p->sprite->pos[0] - mass.r_position[0]);
			top[1] = v_max(top[1], p->sprite->pos[1] - mass.r_position[1]);
			top[2] = v_max(top[2], p->sprite->pos[2] - mass.r_position[2]);
			bottom[0] = v_min(bottom[0], p->sprite->pos[0] - mass.r_position[0]);
			bottom[1] = v_min(bottom[1], p->sprite->pos[1] - mass.r_position[1]);
			bottom[2] = v_min(bottom[2], p->sprite->pos[2] - mass.r_position[2]);
		}
	}
	mass.bbox.set(bottom, top);
	mass.bbox.expand();
	mass.bound_radius = v_max(bottom.length(), top.length());
}

void particles_e::system()
{
	entity_t::system();
}

void particles_e::handler()
{
	float dt = (float)server->loc_tdelta;
	float rate = v_max(rate_min, rate_max);
	particle_e::handler();
	spawn_delay -= dt * (rate_scale.value * 0.01f);
	if (rate > 0.0f && active.value && !pending_signal && spawn_delay <= 0.0f) {
		on_spawn.send(sid, uid, spawn());
		if (rate_max > -1.0f)
			spawn_delay = random(rate_min, rate_max);
		else
			spawn_delay = rate_min;
		if (spawn_delay != 0.0f)
			spawn_delay = 1.0f / spawn_delay;
	} else if (on_spawn.value) {
		on_spawn.send(sid, uid, 0);
	}
	vf_95(get_world_pos(), dt);
}

// The base value plus the value of the graph at this time
float particles_e::graph_value(float base, float time, float span, const float *graph, int count)
{
	if (span <= 0.0f || count <= 0)
		return base;
	if (count == 1)
		return graph[0] + base;
	float n = (float)(count - 1);
	float step = span / n;
	int i = (int)(time / span * n);
	float start = i * step;
	float end = start + step;
	return (time - start) / (end - start) * (graph[i + 1] - graph[i]) + graph[i] + base;
}

float particles_e::random(float min, float max)
{
	return min + (max - min) * ((rand() % 10000) * 0.0001f);
}

// The names are ours.
#define LIMIT_COLOR(c) __min((unsigned int)(c), 255)
#define PACK_RGBA(r, g, b, a) (((LIMIT_COLOR(a) << 8 | LIMIT_COLOR(b)) << 8 | LIMIT_COLOR(g)) << 8 | LIMIT_COLOR(r))

int particles_e::spawn()
{
	vec3_t pos = get_world_pos();
	int spawned = 0;
	int count;
	if (spawn_max > -1)
		count = (int)random((float)spawn_min, (float)spawn_max);
	else
		count = spawn_min;
	for (int i = 0; i < count; i++) {
		particle_t *p = get_particle();
		if (!p)
			return spawned;
		if (mass.dimensions.length_squared() > 0.001) {
			p->sprite->pos = pos;
			p->sprite->pos[0] += random(-mass.dimensions[0], mass.dimensions[0]);
			p->sprite->pos[1] += random(-mass.dimensions[1], mass.dimensions[1]);
			p->sprite->pos[2] += random(-mass.dimensions[2], mass.dimensions[2]);
		} else {
			p->sprite->pos = pos;
			vec3_t offset(0.0f, 0.0f, random(0.0f, radius));
			vec3_t angles((float)(rand() % 360), (float)(rand() % 360), (float)(rand() % 360));
			offset.rotate(angles);
			p->sprite->pos += offset;
		}
		if (scale_max > -1)
			p->size = random((float)scale_min, (float)scale_max);
		else
			p->size = (float)scale_min;
		p->size *= 0.01f;
		p->sprite->size = p->size;
		if (rotation_max > -1)
			p->sprite->rotation = random((float)rotation_min, (float)rotation_max);
		else
			p->sprite->rotation = (float)rotation_min;
		if (spin_max)
			p->spin = random((float)spin_min, (float)spin_max);
		else
			p->spin = (float)spin_min;
		ypr_2_cartes(&p->velocity, velocity_dir);
		vec3_t cone(random(0.0f, velocity_cone), random(0.0f, velocity_cone), random(0.0f, velocity_cone));
		p->velocity.rotate_delta(cone);
		p->velocity *= velocity_max > velocity_min ? random(velocity_min, velocity_max) : velocity_min;
		for (int j = 0; j < 3; j++) {
			if (acceleration_max[j] != 0.0f)
				p->acceleration[j] = random(acceleration_min[j], acceleration_max[j]);
			else
				p->acceleration[j] = acceleration_min[j];
		}
		if (life_span_max > -1.0f)
			p->life_span = random(life_span_min, life_span_max);
		else
			p->life_span = life_span_min;
		p->life = p->life_span;
		unsigned char r = (unsigned char)random(color_min[0], color_max[0]);
		unsigned char g = (unsigned char)random(color_min[1], color_max[1]);
		unsigned char b = (unsigned char)random(color_min[2], color_max[2]);
		if (alpha_max > -1)
			p->alpha = random((float)alpha_min, (float)alpha_max) * 0.01f;
		else
			p->alpha = (float)alpha_min * 0.01f;
		if (alpha_type == 0) {
			p->sprite->color = PACK_RGBA(r, g, b, (int)p->alpha * 255);
		} else if (alpha_type == 1) {
			p->sprite->color = PACK_RGBA((int)p->alpha * 255, (int)p->alpha * 255, (int)p->alpha * 255, 255);
		} else {
			p->sprite->color = PACK_RGBA((int)p->alpha * 255, (int)p->alpha * 255, (int)p->alpha * 255, (int)p->alpha * 255);
		}
		p->sprite->uv0.set(0.0f, 0.0f);
		p->sprite->uv1.set(1.0f, 1.0f);
		spawned++;
	}
	return spawned;
}

bool particles_e::edit_evalue_valid(evalue_def_t *def)
{
	if (!strcmp(def->name, "radius") && mass.dimensions.length_squared() > 0.001)
		return false;
	return true;
}

bool particles_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	return false;
}

// Lines of the editor: one command takes the next vertices of v. The macros are ours.
#define ADD_COMMAND(t, vertex_count, c) \
	commands[n].type = t; \
	commands[n].offset = nv; \
	commands[n].count = vertex_count; \
	commands[n].color = c; \
	nv += vertex_count; \
	n++;

#define ADD_LINE(p0, p1, c) \
	v[nv] = p0; \
	v[nv + 1] = p1; \
	ADD_COMMAND(DTE_LINE, 2, c)

#define ADD_FACE(p0, p1, p2, p3, c) \
	v[nv] = p0; \
	v[nv + 1] = p1; \
	v[nv + 2] = p2; \
	v[nv + 3] = p3; \
	v[nv + 4] = p0; \
	ADD_COMMAND(DTE_LINE_STRIP, 5, c)

// Two faces and the four edges between them
#define ADD_BOX(p, c) \
	ADD_FACE(p[0], p[1], p[3], p[2], c) \
	ADD_FACE(p[4], p[5], p[7], p[6], c) \
	ADD_LINE(p[0], p[4], c) \
	ADD_LINE(p[1], p[5], c) \
	ADD_LINE(p[3], p[7], c) \
	ADD_LINE(p[2], p[6], c)

// Editor: the bounds of the particles (blue) and the box of the emitter
int particles_e::edit_draw(edit_draw_command_t *commands, vec3_t *v, edit_draw_state_t state, const vec3_t &)
{
	int n = 0;
	int nv = 0;
	bbox_t box;
	matrix_t matrix;
	matrix.unify();
	matrix.translate(mass.r_position);
	if (state == DSE_SELECTED || state == DSE_GHOST) {
		if (bounds.length_squared() > 0.001f) {
			box.set(-bounds[0], -bounds[1], -bounds[2], bounds[0], bounds[1], bounds[2]);
			box.expand();
			box.transform(&matrix);
			ADD_BOX(box.transformed, 0xff)
		}
	}
	if (state == DSE_SELECTED || state == DSE_GHOST) {
		if (mass.dimensions.length_squared() > 0.001) {
			box.set(-mass.dimensions[0], -mass.dimensions[1], -mass.dimensions[2], mass.dimensions[0], mass.dimensions[1], mass.dimensions[2]);
			box.expand();
			box.transform(&matrix);
			ADD_BOX(box.transformed, 0)
		}
	}
	return n;
}
