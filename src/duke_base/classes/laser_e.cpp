// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/laser_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_laser = "laser";

static const int def_width = 2;
static const bool def_start_active = true;
static const bool def_world_collide = true;
static const bool def_actor_collide = true;
static vec3_t def_target(0.0f, 0.0f, 0.0f);

evalue_def_t laser_e::evd_start_active = { &object_e::evd_useable, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(laser_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t laser_e::evd_shader = { &laser_e::evd_start_active, "shader", 0, "", ET_FILE, 0x0, 64, -1, offsetof(laser_e, shader), -1, -1, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t laser_e::evd_target = { &laser_e::evd_shader, "target", 0, &def_target, ET_POINT, 0x820, sizeof(vec3_t), -1, offsetof(laser_e, target), -1, -1, 0, ME_POINT, 0 };
evalue_def_t laser_e::evd_width = { &laser_e::evd_target, "width", 0, &def_width, ET_INT, 0x0, sizeof(int), -1, offsetof(laser_e, width), -1, -1, 0, ME_INT, 0 };
evalue_def_t laser_e::evd_world_collide = { &laser_e::evd_width, "world_collide", 0, &def_world_collide, ET_BOOL, 0x0, 1, -1, offsetof(laser_e, world_collide), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t laser_e::evd_actor_collide = { &laser_e::evd_world_collide, "actor_collide", 0, &def_actor_collide, ET_BOOL, 0x0, 1, -1, offsetof(laser_e, actor_collide), -1, -1, 0, ME_BOOL, 0 };

laser_e::~laser_e()
{
}

void laser_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &active.value, 4);
}

void laser_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &active.value, 4);
}
