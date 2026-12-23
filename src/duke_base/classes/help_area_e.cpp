// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/help_area_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/game_process.h"
#include <string.h>
#include <ctype.h>
#include <stddef.h>


static bool def_show_multiple = true;
static float def_display_time = 2.0f;
static int def_hint_level = 0;
static bool def_pause_game = false;

evalue_def_t help_area_e::evd_message = { class_1379c8::last_evalue_def(), "message", 0, "", ET_STRING, 0x0, 256, -1, offsetof(help_area_e, message), -1, -1, 0, ME_STRING, 0 };
evalue_def_t help_area_e::evd_hint_level = { &help_area_e::evd_message, "hint_level", 0, &def_hint_level, ET_INT, 0x0, sizeof(int), -1, offsetof(help_area_e, hint_level), -1, -1, 0, ME_INT, 0 };
evalue_def_t help_area_e::evd_show_multiple = { &help_area_e::evd_hint_level, "show_multiple", 0, &def_show_multiple, ET_BOOL, 0x0, 1, -1, offsetof(help_area_e, show_multiple), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t help_area_e::evd_display_time = { &help_area_e::evd_show_multiple, "display_time", 0, &def_display_time, ET_REAL, 0x0, 4, -1, offsetof(help_area_e, display_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t help_area_e::evd_pause_game = { &help_area_e::evd_display_time, "pause_game", 0, &def_pause_game, ET_BOOL, 0x0, 1, -1, offsetof(help_area_e, pause_game), -1, -1, 0, ME_BOOL, 0 };

help_area_e::help_area_e()
{
	shown = false;
	show_multiple = def_show_multiple;
	showing = false;
	display_time = def_display_time;
	hint_level = def_hint_level;
	pause_game = def_pause_game;
	time = 0.0f;
	message[0] = 0;
	start_time = 0.0f;
	ready = true;
	memset(impulses, 0, sizeof(impulses));
}

help_area_e::~help_area_e()
{
}

void help_area_e::vf_111(actor_player_e *player)
{
	if (area_active.value && !game_module->game->paused && (player->type & 2) && (player->type_user & 0x100)) {
		if (vf_110(player)) {
			if (!showing && (!pause_game || player->field_b7c != 3 || player->on_ground) && (show_multiple || !shown) && ready == true) {
				sub_99c20();
				ready = false;
			}
		} else {
			ready = true;
		}
	}
}

void help_area_e::init()
{
	class_1379c8::init();
	for (int i = 0; i < (int)strlen(message); i++)
		message[i] = toupper(message[i]);
	pause_game = false;
}

void help_area_e::system()
{
	actor_player_e *player = game_module->sub_e7060(0);
	entity_t::system();
	if (showing && pause_game && !game_module->game->field_568) {
		bool pressed = false;
		if (player)
			player->field_ebf = true;
		if (sys_get_time() - start_time > 0.5) {
			for (int i = 0; i < 11; i++) {
				pressed |= inp_impulse_value(101 + i, 0) > impulses[i] ? true : false;
				impulses[i] = inp_impulse_value(101 + i, 0);
			}
			if (pressed) {
				if (!strcmp(game_module->game->help_message.get_text(), message))
					game_module->game->sub_e52a0(message, 0.0f, pause_game);
				game_module->game->sub_e4a20(false);
				showing = false;
			}
		}
	}
}

void help_area_e::handler()
{
	class_1379c8::handler();
	if (showing) {
		if (time >= display_time) {
			if (!strcmp(game_module->game->help_message.get_text(), message))
				game_module->game->sub_e52a0(message, 0.0f, pause_game);
			showing = false;
		} else {
			if (time == 0.0f)
				game_module->game->sub_e52a0(message, -1.0f, pause_game);
			if (pause_game && !game_module->game->field_568)
				game_module->game->sub_e4a20(true);
			else
				time += (float)server->loc_tdelta;
		}
	}
}

void help_area_e::sub_99c20()
{
	if (hint_level <= v_atoi(cvar_get("g_hint_level")->value)) {
		showing = true;
		shown = true;
		time = 0.0f;
		start_time = sys_get_time();
		for (int i = 0; i < 11; i++)
			impulses[i] = 3.37e38f;
	}
}

void help_area_e::store_user_state(void *file)
{
	int version = 1;
	class_1379c8::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &shown, 1);
}

void help_area_e::restore_user_state(void *file)
{
	class_1379c8::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &shown, 1);
}

void help_area_e::destroy()
{
	entity_t::destroy();
}

const char *classname_help_area = "help_area";
