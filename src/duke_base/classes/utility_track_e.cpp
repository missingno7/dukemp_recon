// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/utility_track_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_utility_track = "utility_track";

static const float def_route_speed = 100.0f;
static vec3_t def_route_orient(0.0f, 0.0f, 0.0f);
static vec3_t def_route_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_route_point(0.0f, 0.0f, 0.0f);
static bool def_draw_loop = false;

evalue_def_t utility_track_e::evd_draw_loop = { &object_e::evd_useable, "draw_loop", 0, &def_draw_loop, ET_BOOL, 0x0, 1, -1, offsetof(utility_track_e, draw_loop), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t utility_track_e::evd_route_point = { &utility_track_e::evd_draw_loop, "route_point", 0, &def_route_point, ET_POINT, 0x382, sizeof(vec3_t), 8, 0xa14, -1, 0xa18, 0, ME_POINT, 0 };
evalue_def_t utility_track_e::evd_route_dir = { &utility_track_e::evd_route_point, "route_dir", 0, &def_route_dir, ET_POINT, 0x122, sizeof(vec3_t), 8, 0xa1c, -1, 0xa20, 0, ME_POINT, 0 };
evalue_def_t utility_track_e::evd_route_orient = { &utility_track_e::evd_route_dir, "route_orient", 0, &def_route_orient, ET_ANGLEPOINT, 0x142, sizeof(vec3_t), 8, 0xa24, -1, 0xa28, 0, ME_POINT, 0 };
evalue_def_t utility_track_e::evd_route_speed = { &utility_track_e::evd_route_orient, "route_speed", 0, &def_route_speed, ET_REAL, 0x102, 4, 8, 0xa2c, -1, 0xa30, 0, ME_REAL, 0 };
evalue_def_t utility_track_e::evd_track = { &utility_track_e::evd_route_speed, "track", 0, 0, ET_STRUCT, 0x100, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"route_point route_dir route_orient route_speed" };
evalue_def_t utility_track_e::evd_end_link_name = { &utility_track_e::evd_track, "end_link_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(utility_track_e, end_link_name), -1, -1, 0, ME_STRING, 0 };

void utility_track_e::edit_init()
{
	entity_base_t::edit_init();
	if ((unsigned int)route_orient_count < route_point_count) {
		set_value_size("route_orient", route_point_count);
	}
}
