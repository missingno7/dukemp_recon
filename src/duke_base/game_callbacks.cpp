// Functions that the engine calls: buttons of the user interface, localised text, pictures of the screen. The variables of the console, the
// process of the module. A file of its own: its copy of
// main_menu_command lies at 0x174694, that of game_process.cpp at 0x173300. Names ours.
#include <string.h>
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/ui_event.h"
#include "game/module_process.h"
#include "p3/if_vfs.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"

bool write_bmp(void *file, const hbmp_t *bitmap);	// bitmap_file.cpp

void unload_assets();	// register_assets.cpp
int module_signal = 0;	// 0x1869b0: last signal of the process

int control_flags(ui_event_t *event)
{
	int flags = 0;
	if (event->type == UIE_KEY) {
		if (!event->key.flags) {
			if (event->key.down) {
				if (event->key.code == 0xf)
					flags = 0x40;
				else if (event->key.code == 0x1c || event->key.code == 0x9c)
					flags = 1;
				if (event->key.code == 0xc8)
					flags |= 0x80;
				else if (event->key.code == 0xd0)
					flags |= 0x40;
				if (game_module->field_85) {
					if (event->key.code == 0xcb)
						flags |= 0x80;
					else if (event->key.code == 0xcd)
						flags |= 0x40;
				}
			} else {
				if (event->key.code == 0x1c || event->key.code == 0x9c)
					flags = 2;
				else if (event->key.code == 0xcb)
					flags = 4;
				else if (event->key.code == 0xcd)
					flags = 8;
				else if (event->key.code == 0xc8)
					flags = 0x10;
				else if (event->key.code == 0xd0)
					flags = 0x20;
			}
		} else if ((event->key.flags & 3) && event->key.down && event->key.code == 0xf) {
			flags = 0x80;
		}
	}
	if (event->type == UIE_POINTER) {
		if (event->pointer.button & 1) {
			if (event->pointer.down)
				flags |= 1;
			else
				flags |= 2;
		}
	}
	if (event->type == UIE_JOY) {
		if (event->joy.buttons & 1) {
			if (event->joy.down)
				flags |= 1;
			else
				flags |= 2;
		}
		if (event->joy.dir[0])
			flags |= 4;
		else if (event->joy.dir[1])
			flags |= 8;
		else if (event->joy.dir[2])
			flags |= 0x80;
		else if (event->joy.dir[3])
			flags |= 0x40;
	}
	return flags;
}

const char *localize(const char *text)
{
	static char buffer[10000];
	strcpy(buffer, text);
	if (game_module)
		game_module->sub_e8070(text, buffer, sizeof(buffer));
	return buffer;
}

void picture_taken(const hbmp_t *picture)
{
	const hbmp_t *bitmap = picture;
	char path[256] = {0};
	char index[256] = {0};
	game_base_proc_t *game = game_module->game;
	hbmp_t scaled;
	void *f;
	memset(&scaled, 0, sizeof(scaled));
	if (game->shot_name.get_length() == 0) {
		if (!game_module->sub_e9560(path, sizeof(path), index, sizeof(index))) {
			error("screenshot directory full!");
			return;
		}
		vfs_unlink(path);
		f = vfs_open(path, 0x701, 0666);
	} else {
		v_strncpy(path, game->shot_name.get_text(), sizeof(path) - 1);
		f = vfs_open(game->shot_name.get_text(), 0x101, 0666);
	}
	if (game->shot_height > 0 && game->shot_width > 0) {
		scaled.type = (hbmp_type)1;
		scaled.x_size = game->shot_width;
		scaled.y_size = game->shot_height;
		scaled.surface = mem_sys_alloc((((scaled.x_size + 1) * 3) & ~3) * scaled.y_size);
		hbmp_resample(&scaled, bitmap);
		bitmap = &scaled;
	}
	if (f) {
		if (write_bmp(f, bitmap))
			message("screen shot: %s", path);
		else
			message("could not save bitmap: %s", path);
		vfs_close(f);
		if (index[0])
			game_module->sub_e9600(path, index);
	} else {
		error("could not create file [%s]", path);
	}
	if (scaled.surface)
		mem_sys_free(scaled.surface);
	if (game->unk_563) {
		game->sub_e33e0(0);
		game->unk_563 = false;
	} else if (game->unk_562) {
		game->menu_command.set(main_menu_command);
		game->sub_e0ae0(10);
		game->unk_562 = false;
	}
}

// Variables of the console; name, value and flags are data of the original. The last flag marks a cheat.
cvar_t g_debug = { "g_debug", "0", 0, 0, true };
cvar_t g_minicon = { "g_minicon", "0", 0, 0, true };
cvar_t g_hud = { "g_hud", "1", 0, 0, true };
cvar_t g_gravity = { "g_gravity", "1800", 0, 0, false, false, true };
cvar_t g_demo = { "g_demo", "0", 0, 0, true };
cvar_t g_gore = { "g_gore", "1", 0, 0, true };
cvar_t g_gore_pass = { "g_gore_pass", "", 2, 0, true };
cvar_t g_hint_arrows = { "g_hint_arrows", "1", 0, 0, true };
cvar_t g_hint_level = { "g_hint_level", "1", 0, 0, true };
cvar_t g_map_info = { "g_map_info", "0", 0, 0, true };
cvar_t g_rpg = { "g_rpg", "0", 0, 0, true, false, true };
cvar_t g_fps = { "g_fps", "0", 0, 0, true, false, true };
cvar_t g_ignore_duke = { "g_ignore_duke", "0", 0, 0, false, false, true };
cvar_t g_shadows = { "g_shadows", "1", 0, 0, true };
cvar_t g_effects = { "g_effects", "2", 0, 0, true };
cvar_t g_zoom_type = { "g_zoom_type", "0", 0, 0, true };
cvar_t g_autoswitch = { "g_autoswitch", "1", 0, 0, true };
cvar_t g_cd_drive = { "g_cd_drive", "", 2, 0, true };
cvar_t g_p_speed = { "g_p_speed", "300", 1, 0, false, false, true };
cvar_t g_p_stair = { "g_p_stair", "15", 1, 0, false, false, true };
cvar_t g_p_grab = { "g_p_grab", "20", 1, 0, false, false, true };
cvar_t g_p_aa = { "g_p_aa", "1500", 1, 0, false, false, true };
cvar_t g_p_da = { "g_p_da", "10", 1, 0, false, false, true };
cvar_t g_p_ag = { "g_p_ag", "1400", 1, 0, false, false, true };
cvar_t g_p_dg = { "g_p_dg", "2000", 1, 0, false, false, true };
cvar_t g_p_jump = { "g_p_jump", "600", 1, 0, false, false, true };
cvar_t g_p_fall = { "g_p_fall", "600", 1, 0, false, false, true };
cvar_t g_p_boost = { "g_p_boost", "400", 1, 0, false, false, true };
cvar_t g_p_boost_up = { "g_p_boost_up", "400", 1, 0, false, false, true };
cvar_t g_p_boost_down = { "g_p_boost_down", "300", 1, 0, false, false, true };
cvar_t g_p_boost_sweet = { "g_p_boost_sweet", "200", 1, 0, false, false, true };
cvar_t g_p_hang1 = { "g_p_hang1", "700", 1, 0, false, false, true };
cvar_t g_p_hang2 = { "g_p_hang2", "100", 1, 0, false, false, true };
cvar_t g_p_jet_i = { "g_p_jet_i", "1600", 1, 0, false, false, true };
cvar_t g_p_jet_v = { "g_p_jet_v", "2100", 1, 0, false, false, true };
cvar_t g_p_jet_h = { "g_p_jet_h", "600", 1, 0, false, false, true };
cvar_t g_p_jet_max = { "g_p_jet_max", "400", 1, 0, false, false, true };
cvar_t g_p_cam_vtol = { "g_p_cam_vtol", "1.00", 1, 0, false, false, true };
cvar_t g_p_cam_htol = { "g_p_cam_htol", "0.01", 1, 0, false, false, true };
cvar_t g_p_god = { "g_p_god", "0", 0, 0, false, false, true };
cvar_t g_p_hover = { "g_p_hover", "0", 1, 0, true, false, true };
cvar_t g_off_window = { "g_off_window", "0.4", 1, 0, false, false, true };
cvar_t g_off_hspeed = { "g_off_hspeed", "300", 1, 0, false, false, true };
cvar_t g_off_htol = { "g_off_htol", "0.4", 1, 0, false, false, true };
cvar_t g_off_hfactor = { "g_off_hfactor", "2", 1, 0, false, false, true };
cvar_t g_off_hidle = { "g_off_hidle", "0.2", 1, 0, false, false, true };
cvar_t g_off_uline = { "g_off_uline", "0.8", 1, 0, false, false, true };
cvar_t g_off_dline = { "g_off_dline", "1.0", 1, 0, false, false, true };
cvar_t g_cam_near = { "g_cam_near", "16", 1, 0, false, false, true };
cvar_t g_cam_far = { "g_cam_far", "8000", 1, 0, false, false, true };
cvar_t g_cam_fov = { "g_cam_fov", "50", 1, 0, false, false, true };
cvar_t g_cam_vspring = { "g_cam_vspring", "2.500", 1, 0, false, false, true };
cvar_t g_cam_vdamp = { "g_cam_vdamp", "0.100", 1, 0, false, false, true };
cvar_t g_cam_hspring = { "g_cam_hspring", "5.000", 1, 0, false, false, true };
cvar_t g_cam_hdamp = { "g_cam_hdamp", "0.100", 1, 0, false, false, true };
cvar_t g_cam_rspring = { "g_cam_rspring", "5.000", 1, 0, false, false, true };
cvar_t g_cam_rdamp = { "g_cam_rdamp", "0.300", 1, 0, false, false, true };
cvar_t g_cam_fly_speed = { "g_cam_fly_speed", "1000", 1, 0, true };
cvar_t g_cam_fly_spin = { "g_cam_fly_spin", "10", 1, 0, true };
cvar_t g_cam_speed = { "g_cam_speed", "600", 1, 0, false, false, true };
cvar_t g_cam_accel_f = { "g_cam_accel_f", "4", 1, 0, false, false, true };
cvar_t g_cam_decel_f = { "g_cam_decel_f", "5", 1, 0, false, false, true };
cvar_t g_cam_trans = { "g_cam_trans", "1.5", 1, 0, false, false, true };
cvar_t g_dval0 = { "g_dval0", "0", 1, 0, true };
cvar_t g_dval1 = { "g_dval1", "0", 1, 0, true };
cvar_t g_dval2 = { "g_dval2", "0", 1, 0, true };
cvar_t g_dval3 = { "g_dval3", "0", 1, 0, true };
cvar_t g_dval4 = { "g_dval4", "0", 1, 0, true };
cvar_t g_dval5 = { "g_dval5", "0", 1, 0, true };
cvar_t g_dval6 = { "g_dval6", "0", 1, 0, true };
cvar_t g_dval7 = { "g_dval7", "0", 1, 0, true };
cvar_t g_dval8 = { "g_dval8", "0", 1, 0, true };
cvar_t g_dval9 = { "g_dval9", "0", 1, 0, true };

module_proc_t::module_proc_t(void *handle) : dlguard_proc_t(handle)
{
}

void module_proc_t::system()
{
	vprocess_t::system();
	if (pending_signal) {
		unload_assets();
		game_module->release_defs();
	}
	if (pending_signal == GSIG_kill) {
		game_module->shutdown();
		delete game_module;
		game_module = 0;
	}
	module_signal = pending_signal;
}
