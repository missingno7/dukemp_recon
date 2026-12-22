// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/particles_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_particles = "particles";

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
static vec4_t def_color_min(255.0f, 255.0f, 255.0f, 255.0f);
static vec4_t def_color_max(255.0f, 255.0f, 255.0f, 0.0f);
static vec3_t def_dimensions(0.0f, 0.0f, 0.0f);
static vec3_t def_acceleration_max(0.0f, 0.0f, 0.0f);
static vec3_t def_acceleration_min(0.0f, 0.0f, 0.0f);
static vec3_t def_velocity_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_bounds(0.0f, 0.0f, 0.0f);

evalue_def_t particles_e::evd_start_active = { &particle_e::evd_max_particles, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(particles_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particles_e::evd_x_scale = { &particles_e::evd_start_active, "x_scale", 0, &def_x_scale, ET_REAL, 0x8, 4, -1, 0xa54, -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_y_scale = { &particles_e::evd_x_scale, "y_scale", 0, &def_y_scale, ET_REAL, 0x8, 4, -1, 0xa58, -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_face_velocity = { &particles_e::evd_y_scale, "face_velocity", 0, &def_face_velocity, ET_BOOL, 0x0, 1, -1, offsetof(particles_e, face_velocity), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particles_e::evd_collide = { &particles_e::evd_face_velocity, "collide", 0, &def_collide, ET_BOOL, 0x0, 1, -1, offsetof(particles_e, collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particles_e::evd_radius = { &particles_e::evd_collide, "radius", 0, &def_radius, ET_REAL, 0x10, 4, -1, offsetof(particles_e, radius), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_dimensions = { &particles_e::evd_radius, "dimensions", 0, &def_dimensions, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x2b8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_rate_min = { &particles_e::evd_dimensions, "rate_min", 0, &def_rate_min, ET_REAL, 0x0, 4, -1, offsetof(particles_e, rate_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_rate_max = { &particles_e::evd_rate_min, "rate_max", 0, &def_rate_max, ET_REAL, 0x0, 4, -1, offsetof(particles_e, rate_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_spawn_min = { &particles_e::evd_rate_max, "spawn_min", 0, &def_spawn_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, spawn_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_spawn_max = { &particles_e::evd_spawn_min, "spawn_max", 0, &def_spawn_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, spawn_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_life_span_min = { &particles_e::evd_spawn_max, "life_span_min", 0, &def_life_span_min, ET_REAL, 0x0, 4, -1, offsetof(particles_e, life_span_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_life_span_max = { &particles_e::evd_life_span_min, "life_span_max", 0, &def_life_span_max, ET_REAL, 0x0, 4, -1, offsetof(particles_e, life_span_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_acceleration_min = { &particles_e::evd_life_span_max, "acceleration_min", 0, &def_acceleration_min, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, acceleration_min), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_acceleration_max = { &particles_e::evd_acceleration_min, "acceleration_max", 0, &def_acceleration_max, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, acceleration_max), -1, -1, 0, ME_POINT, 0 };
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
evalue_def_t particles_e::evd_scale_delta_graph = { &particles_e::evd_scale_max, "scale_delta_graph", 0, def_scale_delta_graph, ET_STRING, 0x0, 4, -1, offsetof(particles_e, scale_delta_graph), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t particles_e::evd_alpha_min = { &particles_e::evd_scale_delta_graph, "alpha_min", 0, &def_alpha_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, alpha_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_alpha_max = { &particles_e::evd_alpha_min, "alpha_max", 0, &def_alpha_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particles_e, alpha_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particles_e::evd_alpha_delta_graph = { &particles_e::evd_alpha_max, "alpha_delta_graph", 0, def_alpha_delta_graph, ET_STRING, 0x0, 4, -1, offsetof(particles_e, alpha_delta_graph), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t particles_e::evd_alpha_type = { &particles_e::evd_alpha_delta_graph, "alpha_type", 0, &def_alpha_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(particles_e, alpha_type), -1, -1, 0, ME_INT, (void *)enum_alpha_type };
evalue_def_t particles_e::evd_color_min = { &particles_e::evd_alpha_type, "color_min", 0, &def_color_min, ET_COLOR, 0x0, 16, -1, offsetof(particles_e, color_min), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_color_max = { &particles_e::evd_color_min, "color_max", 0, &def_color_max, ET_COLOR, 0x0, 16, -1, offsetof(particles_e, color_max), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particles_e::evd_weight = { &particles_e::evd_color_max, "weight", 0, &def_weight, ET_REAL, 0x0, 4, -1, 0x2d8, -1, -1, 0, ME_REAL, 0 };
evalue_def_t particles_e::evd_bounds = { &particles_e::evd_weight, "bounds", 0, &def_bounds, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particles_e, bounds), -1, -1, 0, ME_POINT, 0 };

void particles_e::draw(const vec3_t &a1)
{
	if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
		particle_e::draw(a1);
	}
}

bool particles_e::edit_val_changed(const char *a1, int a2, const char *a3, const char *a4)
{
	return false;
}

void particles_e::system()
{
	entity_t::system();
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
