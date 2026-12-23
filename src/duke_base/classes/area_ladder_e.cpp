// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_ladder_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_track_e.h"
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

const char *classname_area_ladder = "area_ladder";

extern const char **denum_top_type(void *);
static const char *enum_type[] = { "Perpendicular", (const char *)0, "With track", (const char *)1, "Against track", (const char *)2, 0 };
static const char *enum_top_type[] = { "Stop", (const char *)0, "Climb up", (const char *)1, 0 };
static const char *enum_top_type_perpendicular[] = { "Stop", (const char *)0, 0 };
static int def_top_type = 1;
static int def_type = 0;

evalue_def_t area_ladder_e::evd_type = { class_1379c8::last_evalue_def(), "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_ladder_e, type), -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t area_ladder_e::evd_top_type = { &area_ladder_e::evd_type, "top_type", 0, &def_top_type, ET_DENUM, 0x0, 4, -1, offsetof(area_ladder_e, top_type), -1, -1, 0, ME_INT, (void *)denum_top_type };

area_ladder_e::area_ladder_e()
{
	type_user |= 64;
	type = def_type;
	top_type = def_top_type;
	field_afc = 0;
}

area_ladder_e::~area_ladder_e()
{
}

const char **denum_top_type(void *entity)
{
	return ((area_ladder_e *)entity)->type == 0 ? enum_top_type_perpendicular : enum_top_type;
}

void area_ladder_e::edit_init()
{
	entity_base_t::edit_init();
	if (!type) {
		top_type = 0;
	}
}

bool area_ladder_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	int kind = atoi(value);
	bool result = class_1379c8::edit_val_changed(name, index, value, old_value);
	if (!strcmp(name, "type")) {
		if (kind == 0)
			top_type = 0;
		else
			top_type = 1;
		return true;
	}
	return result;
}

bool area_ladder_e::sub_9a360(actor_player_e *player, bool *below_top)
{
	bool above = false;
	vec3_t from, to;
	get_range(&from, &to);
	mass.axial.matrix.mult_point(&from);
	mass.axial.matrix.mult_point(&to);
	float bottom = V_MIN(from[1], to[1]);
	if (player->get_world_pos()[1] - player->mass.dimensions[1] > bottom + player->mass.dimensions[1])
		above = true;
	if (below_top) {
		*below_top = false;
		float top = V_MAX(from[1], to[1]);
		if (player->get_world_pos()[1] + player->mass.dimensions[1] <= top)
			*below_top = true;
	}
	return above;
}

bool area_ladder_e::sub_9a460(actor_player_e *player, bool *)
{
	bool below_top = false;
	if ((float)player->server->loc_time - field_afc > (double)0.3f) {
		bool above = sub_9a360(player, &below_top);
		vec3_t pos;
		pos = player->get_world_pos() + vec3_t(0.0f, player->mass.dimensions[1], 0.0f);
		if ((type == 1 || type == 2) && player->field_b20 && player->vf_100()[1] < 0.0f) {
			bool with_track = player->field_b20->vf_115(player) != 0;
			if ((with_track && type == 1) || (!with_track && type == 2)) {
				if (inside(pos))
					return true;
			}
		}
		if (player->field_e00 & 8) {
			if (inside(pos))
				return true;
		} else if (!(player->field_e00 & 0x200) && (player->field_e00 & 0x10) && !(player->field_e04 & 0x10) && above && below_top) {
			return true;
		}
	}
	return false;
}
