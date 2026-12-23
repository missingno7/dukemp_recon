// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/game_track_auto_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include <string.h>
#include <stddef.h>

const char *classname_game_track_auto = "game_track_auto";

static const char *enum_auto_type[] = { "Normal", (const char *)0, "Force Both", (const char *)1, "Force Forward", (const char *)2, "Force Back", (const char *)3, 0 };
static bool def_hint_arrow = true;
static float def_arrow_dist_start = 110.0f;
static float def_arrow_dist_end = 110.0f;
static int def_auto_type = 0;

evalue_def_t game_track_auto_e::evd_auto_type = { game_track_e::last_evalue_def(), "auto_type", 0, &def_auto_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(game_track_auto_e, auto_type), -1, -1, 0, ME_INT, (void *)enum_auto_type };
evalue_def_t game_track_auto_e::evd_hint_arrow = { &game_track_auto_e::evd_auto_type, "hint_arrow", 0, &def_hint_arrow, ET_BOOL, 0x0, 1, -1, offsetof(game_track_auto_e, hint_arrow), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t game_track_auto_e::evd_arrow_dist_start = { &game_track_auto_e::evd_hint_arrow, "arrow_dist_start", 0, &def_arrow_dist_start, ET_REAL, 0x0, 4, -1, offsetof(game_track_auto_e, arrow_dist_start), -1, -1, 0, ME_REAL, 0 };
evalue_def_t game_track_auto_e::evd_arrow_dist_end = { &game_track_auto_e::evd_arrow_dist_start, "arrow_dist_end", 0, &def_arrow_dist_end, ET_REAL, 0x0, 4, -1, offsetof(game_track_auto_e, arrow_dist_end), -1, -1, 0, ME_REAL, 0 };

game_track_auto_e::game_track_auto_e()
{
	auto_type = def_auto_type;
	hint_arrow = def_hint_arrow;
	arrow_dist_start = def_arrow_dist_start;
	arrow_dist_end = def_arrow_dist_end;
	start_point = 0;
}

game_track_auto_e::~game_track_auto_e()
{
}

void game_track_auto_e::pre_init()
{
	start_point = (vec3_t *)mem_sys_alloc(route_point_count * sizeof(vec3_t));
	memcpy(start_point, route_point, route_point_count * sizeof(vec3_t));
	game_track_e::pre_init();
}

void game_track_auto_e::destroy()
{
	game_track_e::destroy();
	mem_sys_free(start_point);
	start_point = 0;
}

bool game_track_auto_e::vf_122(class_137378 *object, float *a2, float *a3, bool *a4)
{
	bool result = false;
	actor_player_e *player = (actor_player_e *)object;
	object_e *camera = (object_e *)wm_get_object(0);
	if (a4)
		*a4 = false;
	if (start_point) {
		vec3_t start, end, dir[2];
		start = start_point[0];
		end = start_point[route_point_count - 1];
		float start_dist = start.dist_squared(object->get_world_pos());
		float end_dist = end.dist_squared(object->get_world_pos());
		if (auto_type == 1 || (start_dist <= end_dist && auto_type == 2) || (end_dist <= start_dist && auto_type == 3))
			result = true;
		if ((object->type_user & 0x100) && object->on_ground && !(player->field_e00 & 0x200)) {
			if ((player->field_e00 & 8) && !(player->field_e04 & 8)) {
				if (a4)
					*a4 = true;
				result = true;
			} else if ((player->field_e00 & 0x10) && !(player->field_e04 & 0x10) && object->field_b20 && camera) {
				dir[0] = camera->get_world_pos() - object->get_world_pos();
				dir[0][1] = 0.0f;
				dir[0].normalize();
				dir[1] = end - start;
				if (end_dist < start_dist) {
					dir[1][0] = -dir[1][0];
					dir[1][2] = -dir[1][2];
				}
				dir[1][1] = 0.0f;
				dir[1].normalize();
				if (V3_DOT(dir[1], dir[0]) > 0.8f) {
					result = true;
					if (a4)
						*a4 = true;
				}
			}
		}
		if (a2)
			*a2 = start_dist;
		if (a3)
			*a3 = end_dist;
	}
	return result;
}

void game_track_auto_e::store_user_state(void *file)
{
	int version = 1;
	class_1379c8::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, start_point, route_point_count * sizeof(vec3_t));
}

void game_track_auto_e::restore_user_state(void *file)
{
	int version;
	class_1379c8::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, start_point, route_point_count * sizeof(vec3_t));
}

int game_track_auto_e::vf_112()
{
	return 2;
}

evalue_def_t *game_track_auto_e::get_evalue_root()
{
	return &evd_arrow_dist_end;
}

const char *game_track_auto_e::get_classname()
{
	return classname_game_track_auto;
}
