// Property records of laser_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class laser_e : public object_e { public: static evalue_def_t evd_start_active, evd_shader, evd_target, evd_width, evd_world_collide, evd_actor_collide; };

static const int def_width = 2;
static const bool def_start_active = true;
static const bool def_world_collide = true;
static const bool def_actor_collide = true;
static vec3_t def_target(0.0f, 0.0f, 0.0f);

evalue_def_t laser_e::evd_start_active = { object_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xa64, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t laser_e::evd_shader = { &laser_e::evd_start_active, "shader", 0, "", ET_FILE, 0x0, 64, -1, 0xa20, -1, -1, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t laser_e::evd_target = { &laser_e::evd_shader, "target", 0, &def_target, ET_POINT, 0x820, sizeof(vec3_t), -1, 0xa14, -1, -1, 0, ME_POINT, 0 };
evalue_def_t laser_e::evd_width = { &laser_e::evd_target, "width", 0, &def_width, ET_INT, 0x0, sizeof(int), -1, 0xa60, -1, -1, 0, ME_INT, 0 };
evalue_def_t laser_e::evd_world_collide = { &laser_e::evd_width, "world_collide", 0, &def_world_collide, ET_BOOL, 0x0, 1, -1, 0xa65, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t laser_e::evd_actor_collide = { &laser_e::evd_world_collide, "actor_collide", 0, &def_actor_collide, ET_BOOL, 0x0, 1, -1, 0xa66, -1, -1, 0, ME_BOOL, 0 };
