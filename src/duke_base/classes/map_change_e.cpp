// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/map_change_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_weap_base_e.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include <string.h>
#include <stddef.h>

const char *classname_map_change = "map_change";

static const char *enum_change_type[] = { "Keep Loaded", (const char *)0, "Release Me", (const char *)1, "Release All", (const char *)2, 0 };
static const char *enum_fade_style[] = { "Normal", (const char *)0, "Slow", (const char *)1, "Instant", (const char *)2, 0 };
static const float fade_times[3] = { 0.2f, 2.0f, 0.0f };
static bool def_loading_message = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_change_type = 0;
static int def_fade_style = 0;

evalue_def_t map_change_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t map_change_e::evd_target_map = { &map_change_e::evd_rotation, "target_map", 0, "", ET_STRING, 0x0, 64, -1, offsetof(map_change_e, target_map), -1, -1, 0, ME_STRING, 0 };
evalue_def_t map_change_e::evd_target_dest = { &map_change_e::evd_target_map, "target_dest", 0, "", ET_STRING, 0x0, 64, -1, offsetof(map_change_e, target_dest), -1, -1, 0, ME_STRING, 0 };
evalue_def_t map_change_e::evd_change_type = { &map_change_e::evd_target_dest, "change_type", 0, &def_change_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(map_change_e, change_type), -1, -1, 0, ME_INT, (void *)enum_change_type };
evalue_def_t map_change_e::evd_fade_style = { &map_change_e::evd_change_type, "fade_style", 0, &def_fade_style, ET_ENUM, 0x0, sizeof(int), -1, offsetof(map_change_e, fade_style), -1, -1, 0, ME_INT, (void *)enum_fade_style };
evalue_def_t map_change_e::evd_loading_message = { &map_change_e::evd_fade_style, "loading_message", 0, &def_loading_message, ET_BOOL, 0x0, 1, -1, offsetof(map_change_e, loading_message), -1, -1, 0, ME_BOOL, 0 };

map_change_e::map_change_e()
{
	type_user |= 16;
	target_map[0] = 0;
	target_dest[0] = 0;
	change_type = def_change_type;
	fade_style = def_fade_style;
	loading_message = def_loading_message;
	field_c58 = false;
	field_c60 = 0;
	field_c64 = 0;
	field_c68 = 0;
	field_c5c = 0;
	field_c54 = 0;
	force_change.assign(PA_input);
	force_change.set_type(PT_logical);
	regp(&force_change, "force_change");
	field_c50 = 0;
	class_138a88::vf_112();
}

map_change_e::~map_change_e()
{
}

void map_change_e::init()
{
	area_waypoint_e::init();
	force_change.receive(sid, uid, 0);
}

void map_change_e::vf_111(actor_player_e *a1)
{
	if (target_map[0] && area_active.value) {
		int inside = vf_110(a1);
		if ((a1->type & 2) && (a1->type_user & 0x100)) {
			if (!inside) {
				field_c58 = true;
			} else {
				if (field_c58 && strlen(target_map))
					force_change.send(sid, uid, 1);
				field_c58 = false;
			}
		}
	}
}

void map_change_e::handler()
{
	if (force_change.changed && force_change.value) {
		force_change.reset();
		if (server->flags & 8)
			net_send_u8(1, true);
	} else if (field_c68 <= 0) {
		if (field_c60 > 0) {
			float fade = ((float)server->loc_time - field_c64) / fade_times[fade_style];
			if (game_module->sub_e71b0() >= 1.0f) {
				field_c60 = 0;
				field_c50 = 1;
			} else {
				game_module->sub_e7170(fade, loading_message, false);
			}
		} else if (field_c60 < 0) {
			field_c60 = 0;
		}
	} else {
		field_c68--;
		field_c64 = server->loc_time;
	}
	if (field_c50)
		sub_9ad00();
}

void map_change_e::net_recv_update(bool)
{
	unsigned char msg;
	while (net_receive_u8(&msg) > 0) {
		if (msg == 1) {
			field_c5c = game_module->sub_e7060(server);
			field_c60 = 1;
			field_c64 = server->loc_time;
			if (fade_times[fade_style] == 0.0f)
				game_module->sub_e7170(1.0f, loading_message, false);
		}
	}
}
