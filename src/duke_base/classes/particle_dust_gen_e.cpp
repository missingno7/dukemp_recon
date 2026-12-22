// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/particle_dust_gen_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_particle_dust_gen = "particle_dust_gen";

static const int def_particles = 1;
static const int def_vel_min = 35;
static const int def_vel_max = 70;
static const float def_scale = 1.0f;
static const int def_yaw_cone = 60;
static const float def_gravity_scale = 1e-45f;
static const bool def_face_velocity = false;
static const float def_growth = 2.0f;
static const int def_alpha_mask = -16777216;
static const float def_life_time = 0.5f;
static vec3_t def_part_random(0.0f, 0.0f, 0.0f);

evalue_def_t particle_dust_gen_e::evd_particles = { &particle_e::evd_max_particles, "particles", 0, &def_particles, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, particles), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_vel_min = { &particle_dust_gen_e::evd_particles, "vel_min", 0, &def_vel_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, vel_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_vel_max = { &particle_dust_gen_e::evd_vel_min, "vel_max", 0, &def_vel_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, vel_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_scale = { &particle_dust_gen_e::evd_vel_max, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_dust_gen_e::evd_yaw_cone = { &particle_dust_gen_e::evd_scale, "yaw_cone", 0, &def_yaw_cone, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, yaw_cone), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_gravity_scale = { &particle_dust_gen_e::evd_yaw_cone, "gravity_scale", 0, &def_gravity_scale, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, gravity_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_dust_gen_e::evd_part_random = { &particle_dust_gen_e::evd_gravity_scale, "part_random", 0, &def_part_random, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particle_dust_gen_e, part_random), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particle_dust_gen_e::evd_face_velocity = { &particle_dust_gen_e::evd_part_random, "face_velocity", 0, &def_face_velocity, ET_BOOL, 0x0, 1, -1, offsetof(particle_dust_gen_e, face_velocity), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particle_dust_gen_e::evd_growth = { &particle_dust_gen_e::evd_face_velocity, "growth", 0, &def_growth, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, growth), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_dust_gen_e::evd_alpha_mask = { &particle_dust_gen_e::evd_growth, "alpha_mask", 0, &def_alpha_mask, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, alpha_mask), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_life_time = { &particle_dust_gen_e::evd_alpha_mask, "life_time", 0, &def_life_time, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, life_time), -1, -1, 0, ME_REAL, 0 };

particle_dust_gen_e::~particle_dust_gen_e()
{
}
