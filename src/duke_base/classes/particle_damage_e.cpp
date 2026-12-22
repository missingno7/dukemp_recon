// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/particle_damage_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_particle_damage = "particle_damage";

static const bool def_face_velocity = false;
static const bool def_smoke = false;
static const float def_scale = 1.0f;
static const int def_min = 3;
static const int def_max = 10;
static vec3_t def_color(1.0f, 1.0f, 1.0f);

evalue_def_t particle_damage_e::evd_sound = { &particle_e::evd_max_particles, "sound", 0, "", ET_STRING, 0x0, 4, -1, offsetof(particle_damage_e, sound), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t particle_damage_e::evd_spray_decal = { &particle_damage_e::evd_sound, "spray_decal", 0, "", ET_STRING, 0x2, 4, 4, 0xa7c, -1, 0xa80, 0, ME_DSTRING, 0 };
evalue_def_t particle_damage_e::evd_face_velocity = { &particle_damage_e::evd_spray_decal, "face_velocity", 0, &def_face_velocity, ET_BOOL, 0x0, 1, -1, offsetof(particle_damage_e, face_velocity), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particle_damage_e::evd_smoke = { &particle_damage_e::evd_face_velocity, "smoke", 0, &def_smoke, ET_BOOL, 0x0, 1, -1, offsetof(particle_damage_e, smoke), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particle_damage_e::evd_scale = { &particle_damage_e::evd_smoke, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(particle_damage_e, scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_damage_e::evd_min = { &particle_damage_e::evd_scale, "min", 0, &def_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_damage_e, min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_damage_e::evd_max = { &particle_damage_e::evd_min, "max", 0, &def_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_damage_e, max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_damage_e::evd_color = { &particle_damage_e::evd_max, "color", 0, &def_color, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particle_damage_e, color), -1, -1, 0, ME_POINT, 0 };

particle_damage_e::~particle_damage_e()
{
}

void particle_damage_e::init()
{
	particle_e::init();
}
