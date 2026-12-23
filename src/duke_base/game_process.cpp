// The process of the game: modes, maps, console commands. Names are ours, except the names of the commands (strings of the original).
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/game_process.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/ai_server.h"
#include "game/gen/actor_camera_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/class_130c50.h"
#include "game/game_material.h"
#include "game/monst_types.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/script_entity_e.h"
#include "game/gen/ui_hdl_hud_e.h"
#include "game/gen/ui_hdl_nuke_e.h"
#include "game/gen/ui_window_e.h"
#include "game/ui_event.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_frame_e.h"
#include "p3/if_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_render.h"
#include "p3/p3_image.h"
#include "p3/if_rend.h"
#include "p3/if_pml.h"
#include "p3/if_vfs.h"
#include "p3/p3_system.h"
#include "p3/if_material.h"
#include "p3/if_decal.h"

// Engine functions as src/prism3d defines them
struct cmd_t;
P3_IF(ui_window_e *, ui_winsert_src, (const char *, const char *, int, const char *, const char *));
P3_IF(void, ui_wremove, (ui_window_e *));
P3_IF(void, ui_pinsert, (int, entity_t *));
P3_IF(void, ui_pshow, (int));
P3_IF(void, ui_set_ctrlcallback, (ui_ctrl_proc_t));
P3_IF(void, ui_worder, (ui_window_e *, int));
P3_IF(vdatalist_t *, spawn_get_master_world_list, ());
P3_IF(void *, srv_dm_play_gethandle, (entity_proc_t *));
P3_IF(void *, srv_dm_store_gethandle, (entity_proc_t *));
P3_IF(void, srv_dm_play_sethandle, (entity_proc_t *, void *));
P3_IF(void, srv_dm_store_sethandle, (entity_proc_t *, void *));
P3_IF(void, srv_gs_store, (entity_proc_t *, void *));
P3_IF(void, snd_set_current_tag, (entity_proc_t *));
P3_IF(void, snd_enable_tag, (entity_proc_t *, int));
P3_IF(void, wm_object, (int, object_e *));
P3_IF(void, wm_close, (int));
P3_IF(cvar_t *, cvar_get_list, ());
P3_IF(void, inp_set_mouse_state, (int));
P3_IF(void, cmd_register_command, (cmd_t *));
P3_IF(unsigned int, sys_get_random_seed, ());
P3_IF(bool, spawn_connected, ());
P3_IF(bool, spawn_updated, ());
P3_IF(void, spawn_try_connect, (const char *));
P3_IF(entity_proc_t *, spawn_try_connect_world, (const char *));
P3_IF(void *, srv_spawn_request, (entity_proc_t *, const char *, const char *));
P3_IF(entity_t *, srv_spawn_confirm, (entity_proc_t *, void *));
P3_IF(bool, wm_create, (int, void *));
P3_IF(void, wm_profile, (int, int));
P3_IF(void, wm_show, (int));
P3_IF(void, skmod_update_time, (double));

// The time goes through the FPU in 0xe33e0, see entity_t::get_time().
inline double get_server_time(entity_proc_t *server) { return server->loc_time; }

inline double get_server_tdelta(entity_proc_t *server) { return server->loc_tdelta; }

// The process of a map with its own virtual functions, see prism3d/srv.h; names ours.
class map_proc_t : public entity_proc_t {
public:
	virtual int *get_users();	// slot 4
	virtual void add_user();	// slot 5
	virtual void remove_user();	// slot 6
};

struct cmd_t {	// see prism3d/cmd.h
	const char *name;
	void (*func)();
	int hash;
	cmd_t *next;
};

// The user interface process, see ui_mgr_t in src/include/prism3d/ui.h
class ui_process_t {
public:
	vprocess_t unk_0;
	int unk_c8[4];
	void *unk_d8[3];	// members up to world: prism3d/entity_proc.h and srv.h
	vptrlist_t unk_e4[33];
	bmem_manager unk_378;
	vdatalist_t unk_38c;
	bmem_manager unk_39c;
	vptrlist_t unk_3b0[2];
	int panel_count;	// 0x3d8
	vptrlist_t unk_3dc[2];
	bmem_manager unk_404;
	void *unk_418[2];
	ui_window_e *panels[5];	// 0x420
	void show_panel(int i) { if (i < panel_count) panels[i]->vf_77(true); }
	void hide_panel(int i) { if (i < panel_count) panels[i]->vf_77(false); }
};

extern const char *classname_player_start;
extern const int state_version;
P3_IF(entity_proc_t *, spawn_allocate_server, ());
P3_IF(entity_proc_t *, spawn_allocate_world, (const char *));
P3_IF(void, spawn_deallocate_world, (entity_proc_t *));
P3_IF(void, spawn_disconnect_world, (entity_proc_t *));
P3_IF(void, spawn_update_master_list, ());
P3_IF(void, spawn_set_game_proc, (vprocess_t *));
P3_IF(void, srv_gs_restore, (entity_proc_t *, void *));
P3_IF(void, wm_hide, (int));
P3_IF(void, wm_input, (int, entity_t *));
P3_IF(void, decal_api_release, ());

void register_variables();	// game_callbacks.cpp
void precache_explosions(entity_proc_t *server);
extern const int version_major, version_minor, version_build;	// 0x145b50, names ours

int control_flags(ui_event_t *event);	// 0xe60b0
void picture_taken(const hbmp_t *picture);	// 0xe5e40
inline void precache_item(const char *name) { ci_dec_refs(mm_precache(name)); }

void command_quit();
void command_map();
void command_load();
void command_new();
void command_record();
void command_play();
void command_exit();
void command_weap();
void command_kill();
void command_pause();
void command_give();
void command_camera();
void command_letterbox();
void command_overkill();
void command_escape();
void command_help();
void command_quicksave();
void command_save();
void command_quickload();
void command_restart();
void command_screenshot();
void command_use();
void command_credits();
void command_nuke_crash();
void command_skip();

static cmd_t quit_command = { "quit", command_quit };
static cmd_t map_command = { "map", command_map };
static cmd_t load_command = { "load", command_load };
static cmd_t new_command = { "new", command_new };
static cmd_t record_command = { "record", command_record };
static cmd_t play_command = { "play", command_play };
static cmd_t exit_command = { "exit", command_exit };
static cmd_t weap_command = { "weap", command_weap };
static cmd_t kill_command = { "kill", command_kill };
static cmd_t pause_command = { "pause", command_pause };
static cmd_t give_command = { "give", command_give };
static cmd_t camera_command = { "camera", command_camera };
static cmd_t letterbox_command = { "letterbox", command_letterbox };
static cmd_t overkill_command = { "overkill", command_overkill };
static cmd_t escape_command = { "escape", command_escape };
static cmd_t help_command = { "help", command_help };
static cmd_t quicksave_command = { "quicksave", command_quicksave };
static cmd_t save_command = { "save", command_save };
static cmd_t quickload_command = { "quickload", command_quickload };
static cmd_t restart_command = { "restart", command_restart };
static cmd_t screenshot_command = { "screenshot", command_screenshot };
static cmd_t use_command = { "use", command_use };
static cmd_t credits_command = { "credits", command_credits };
static cmd_t nuke_crash_command = { "nuke_crash", command_nuke_crash };
static cmd_t skip_command = { "skip", command_skip };
static const char *checkpoint_prefix = "~~quick_save_point";	// names ours; the second one is read by no code (0x1734bc)
static const char *checkpoint_name = "~~quick_save_point";

game_base_proc_t::game_base_proc_t()
{
	message("Initializing Game Process [Version %d.%d.%d]", version_major, version_minor, version_build);
	world = 0;
	unk_f0 = 0;
	spawn_set_game_proc(this);
	srand(sys_get_random_seed());
	mode_after = 0;
	mode = 0;
	next_mode = 1;
	field_538 = 0;
	timer = 0;
	theme = 0;
	unk_558 = false;
	name_asked = false;
	field_5b4 = 0;
	set_world(0);
	maps.init_mm(4, &mm);
	old_maps.init_mm(4, &mm);
	requests.init_mm(2, &game_module->mm);
	set_name("game_base_proc");
	cmd_register_command(&quit_command);
	cmd_register_command(&map_command);
	cmd_register_command(&load_command);
	cmd_register_command(&new_command);
	cmd_register_command(&record_command);
	cmd_register_command(&play_command);
	cmd_register_command(&exit_command);
	cmd_register_command(&weap_command);
	cmd_register_command(&kill_command);
	cmd_register_command(&pause_command);
	cmd_register_command(&give_command);
	cmd_register_command(&camera_command);
	cmd_register_command(&letterbox_command);
	cmd_register_command(&overkill_command);
	cmd_register_command(&escape_command);
	cmd_register_command(&help_command);
	cmd_register_command(&save_command);
	cmd_register_command(&quicksave_command);
	cmd_register_command(&quickload_command);
	cmd_register_command(&restart_command);
	cmd_register_command(&screenshot_command);
	cmd_register_command(&use_command);
	cmd_register_command(&credits_command);
	cmd_register_command(&nuke_crash_command);
	cmd_register_command(&skip_command);
	process_get("__snd_proc")->lock();
	process_get("__rend_proc")->lock();
	process_get("__inp_proc")->lock();
	process_get("__ui_proc")->lock();
	register_variables();
	unk_e8 = 0;
	decal_api_request(128);
	create_windows();
	field_568 = 0;
	paused = false;
	pointer_time = 0;
	unk_530 = 0;
	field_534 = 0xff;
	skipable_script = 0;
	maps_asleep = false;
	map_difficulty = 1;
	def_pool_t *defs = game_module->sub_e6d10(0);
	if (defs) {
		for (int i = 0; i < 10; i++) {
			def_obj_t *def = defs->find("weap", i);
			if (def) {
				weapon_ammo[i] = atoi(def->get_value("ammo_type", -1));
				weapon_shot_ammo[i] = atoi(def->get_value("ammo_min", -1));
			}
		}
	}
	ai_server = new ai_server_t;
	ai_server->load_sounds();
	help_time = 0;
	help_fade = 0;
	restore_view = false;
	menu_command.set(main_menu_command);
	shot_name.set("");
	shot_width = -1;
	shot_height = -1;
	unk_563 = false;
	unk_562 = false;
	field_564 = false;
	restart_game = false;
	hide_panel();
}

inline vptrlist_t::node_t *get_first(vptrlist_t *list) { return list ? list->get_first() : 0; }

inline vdatalist_t::node_t *get_first(vdatalist_t *list) { return list ? list->get_first() : 0; }

game_base_proc_t::~game_base_proc_t()
{
	spawn_set_game_proc(0);
	process_get("__snd_proc")->unlock();
	process_get("__rend_proc")->unlock();
	process_get("__inp_proc")->unlock();
	process_get("__ui_proc")->unlock();
	sub_e35c0();
	decal_api_release();
	maps.remove_all();
	old_maps.remove_all();
	while (requests.get_first()) {
		delete (map_request_t *)requests.get_first()->ptr;
		requests.remove_first();
	}
	if (ai_server) {
		ai_server->free_sounds();
		delete ai_server;
		ai_server = 0;
	}
}

void game_base_proc_t::sub_e0ae0(int mode)
{
	next_mode = mode;
	set_mode_after(mode);
}

void game_base_proc_t::set_mode_after(int mode)
{
	mode_after = mode;
}

void game_base_proc_t::set_world(entity_proc_t *map)
{
	world = map;
	help_fade = 0;
	help_time = 0;
}

void game_base_proc_t::create_windows()
{
	ui_winsert_src("system_01", "console", 0x49, "hdl_console", "ui/scripts/itm_console.sc");
	cmd_execute("bind_cmd ` \"ui t console:system_01\" 1");
	ui_window_e *pointer = (ui_window_e *)srv_spawn_script((entity_proc_t *)process_get("__ui_proc"), "ui/scripts/itm_mouse_ptr.sc", 0);
	if (pointer) {
		ui_pinsert(0, pointer);
		ui_pshow(0);
		pointer_coords = pointer->coords;
	}
	ui_window_e *window = ui_winsert_src("system_02", "black", 0x24, "ui_hdl_black", "ui/scripts/scr_black.sc");
	ui_wshow(window, 0);
	window = ui_winsert_src("system_03", "letterbox", 0x24, "ui_hdl_letterbox", "ui/scripts/scr_letterbox.sc");
	ui_whide(window);
	window = ui_winsert_src("system_game2", "area_help", 0x24, "ui_handler_default", "ui/scripts/scr_area_help.sc");
	ui_whide(window);
	window = ui_winsert_src("system_game2", "partend", 4, "ui_hdl_part_end", "ui/scripts/scr_part_end.sc");
	ui_whide(window);
	window = ui_winsert_src("system_shortcuts", "shortcuts", 0x6c, "ui_hdl_shortcuts", "ui/scripts/scr_shortcuts.sc");
	ui_wshow(window, 0);
	ui_set_ctrlcallback(control_flags);
}

void game_base_proc_t::handler()
{
	bool visible, ready, started;
	double dt = sys_get_timedelta(&timer);
	vf_6();
	if (theme && world && !paused && mode == 7)
		stop_theme();
	vf_7();
	int new_mode = next_mode;
	if (new_mode != mode) {
		if (new_mode == 6 && mode != new_mode && (nuke_state(0, 0) == 2 || nuke_state(0, 0) == 5))
			play_theme();
		switch (next_mode) {
		case 1:
			sub_e0ae0(2);
			break;
		case 2:
			spawn_try_connect("loop:0:0");
			break;
		case 4:
			if (map_name.get_length() > 0)
				sub_e0ae0(5);
			else
				cmd_execute("ui s intro:screen:ui_hdl_intro ui/scripts/scr_intro.sc");
			break;
		case 5:
			game_module->sub_e7170(1.0f, false, false);
			cmd_execute("ui r intro:screen");
			next_demo(true, true);
			break;
		case 6:
			if (mode != 5 && mode != 11)
				vf_10(0);
			if (mode == 10) {
				ui_window_e *window = ui_wget("screen", "menu_main", 0);
				if (window)
					ui_whide(window);
			}
			if (!maps_asleep)
				game_module->sub_e7170(0, false, false);
			else if (game_module->sub_e71b0() == 1.0f)
				game_module->sub_e7170(1.0f, false, false);
			show_menu(false);
			break;
		case 7:
			hide_panel();
			break;
		case 8:
			show_panel();
			store_progress();
			break;
		case 9:
			show_panel();
			cmd_execute("ui s:m msgbox:dialog:ui_hdl_msgbox ui/scripts/scr_msgbox.sc");
			break;
		case 10:
			if (!paused) {
				sub_e35c0();
				if (world)
					sub_e4a20(true);
			}
			if (world)
				show_menu(false);
			break;
		}
		mode = new_mode;
	}
	switch (mode) {
	case 2:
		if (spawn_connected())
			sub_e0ae0(3);
		break;
	case 3:
		if (!ui_wget("dialog", 0, 1)) {
			// The release of GOG has this check disabled by an edit of the finished DLL (config/oracles.json, post_link_edits)
			if (!game_module->sub_e9340("Duke Nukem - Manhattan Project.msi", "DNMP", cvar_get("g_cd_drive")->value)) {
				ask("@@i_insert_cd@@", "@@i_retry@@", "@@i_quit@@", "", "quit", "", 3);
			} else {
				cmd_execute("ui r :dialog");
				field_564 = true;
				sub_e0ae0(4);
			}
		}
		break;
	case 5:
		if (requests.get_count() == 0) {
			if (map_name.get_length() > 0 || !field_568 || (cvar_get("g_demo") && atoi(cvar_get("g_demo")->value) == -1)
				|| (world && game_module->sub_e7060(world))) {
				sub_e0ae0(6);
				sub_e4a20(true);
			}
		}
		break;
	case 6:
		if (!field_568) {
			if (cvar_get("g_demo") && atoi(cvar_get("g_demo")->value) > -1 && requests.get_count() == 0
				&& (nuke_state(0, 0) == 2 || nuke_state(0, 0) == 5))
				next_demo(false, true);
		} else if (paused && !(world->flags & 2)) {
			struct _stat st;
			vfs_fstat(field_568, &st);
			if (vfs_seek(field_568, 0, SEEK_CUR) >= st.st_size) {
				sub_e35c0();
				show_menu(false);
				if (atoi(cvar_get("g_demo")->value) <= -1)
					vf_10(0);
			}
		} else if (maps_asleep) {
			if (nuke_state(&visible, 0) == 5) {
				if (visible)
					sub_e4a20(false);
				nuke_done();
			}
		}
		break;
	case 7:
		if (paused && !(world->flags & 2)) {
			struct _stat st;
			vfs_fstat(field_568, &st);
			if (vfs_seek(field_568, 0, SEEK_CUR) >= st.st_size) {
				sub_e35c0();
				sub_e0ae0(6);
			}
		} else {
			if (nuke_state(&visible, &ready) == 5 && ready)
				nuke_done();
		}
		break;
	}
	double step = 0;
	nuke_state(0, &started);
	if (!world || mode == 6 || started)
		step = dt;
	else if (world->state == PS_alive)
		step = world->loc_tdelta;
	else if (field_534 != 0xff && dt > 0)
		step = dt;
	if (step > 0)
		skmod_update_time(step);
	if (pending_signal != GSIG_term)
		vf_8(dt);
	vf_9();
	ai_server->update(timer);
	for (vptrlist_t::node_t *node = old_maps.get_first(); node; node = node->next)
		world_free((server_t *)node->ptr);
	old_maps.remove_all();
	if (field_538 > 0 && world) {
		float time = game_module->state->stats.time;
		game_module->state->stats = game_module->state->field_22530;
		if (field_538 != 2) {
			game_module->state->field_2a774 = 1;
			game_module->state->stats.time = time;
		}
		reload_map();
		field_538 = 0;
	}
	check_cheats();
	if (map_name.get_length() > 0 && mode >= 6) {
		sub_e35c0();
		start_game(0, 0, true, false, map_name.get_text(), map_difficulty, -1, -1, false, false);
		map_name.set("");
	}
	if (world)
		enter_map();
}

void game_base_proc_t::check_cheats()
{
	for (cvar_t *v = cvar_get_list(); v; v = v->next) {
		if (!game_module || game_module->state->unk_24[game_module->state->difficulty])
			return;
		if (v->unk_6a && strcmp(v->value, v->def_value)) {
			game_module->state->unk_24[game_module->state->difficulty] = true;
			cheat_message();
		}
	}
}

void game_base_proc_t::cheat_message()
{
	switch (rand() % 3) {
	case 0:
		message("@@cheat001@@");
		break;
	case 1:
		message("@@cheat002@@");
		break;
	case 2:
		message("@@cheat003@@");
		break;
	}
}

void game_base_proc_t::vf_6()
{
	static cvar_t *minicon = 0;
	if (!minicon)
		minicon = cvar_get("g_minicon");
	int rows = v_atoi(minicon->get_value());
	if (rows != unk_e8) {
		unk_e8 = rows % 10;
		if (!unk_e8) {
			ui_window_e *window = ui_wget("system_01", "minicon", 0);
			if (window)
				ui_wremove(window);
			message("mini console disabled");
		} else {
			ui_window_e *window = ui_wget("system_01", "minicon", 0);
			if (!window) {
				window = ui_winsert_src("system_01", "minicon", 0x2c, 0, "ui/scripts/itm_console_mini.sc");
				ui_wshow(window, 0);
			}
			if (window) {
				ui_view_e *view = window->vf_74(1);
				view->coords.b = view->coords.t + unk_e8 * 8;
				view->vf_83(1);
			}
			message("mini console enabled [%d row(s)]", unk_e8);
		}
	}
}

void game_base_proc_t::vf_8(float dt)
{
	ui_window_e *pointer = ui_pget(0);
	if (pointer) {
		rect_t coords = pointer->coords;
		bool moved = pointer_coords.l != coords.l || pointer_coords.t != coords.t;
		if (moved)
			pointer_time = 3.0f;
		else
			pointer_time = V_MAX(0, pointer_time - dt);
		ui_text_e *text = (ui_text_e *)pointer->window->vf_74(1);
		if (text) {
			char pml[256];
			int c = V_MIN(1, pointer_time) * 255.0f;
			sprintf(pml, "<COLOR VALUE=%08X><IMG SRC=ui/shd_global/cursor_pointer.shd>", (((((c << 8) | c) << 8) | c) << 8) | c);
			text->text.set(pml);
			text->vf_83(1);
		}
		pointer_coords = pointer->coords;
	}
}

void game_base_proc_t::system()
{
	if (mode == 12) {
		stop_theme();
		vf_10(0);
		if (spawn_get_master_world_list()->get_count() == 0)
			finish();
	}
	vprocess_t::system();
}

void game_base_proc_t::finish()
{
	if (game_module && game_module->sub_e6cf0(0))
		game_module->sub_e6cf0(0)->unload_anim_sets(true);
	if (game_module)
		game_module->free_materials();
	process_delete_all();
	signal(GSIG_term);
}

void game_base_proc_t::quit()
{
	sub_e0ae0(8);
	set_mode_after(12);
	cmd_execute("ui h console:system_01");
}

// Name for a new game that no file has yet.
const char *game_base_proc_t::sub_e1810()
{
	static char name[32];
	static char filename[32];
	char path[64];
	int n = 1;
	for (;;) {
		if (n == 1)
			sprintf(name, "My Game", n++);
		else
			sprintf(name, "My Game %d", n++);
		strcpy(filename, name);
		strlwr(filename);
		sprintf(path, "save/%s.sav", filename);
		void *f = vfs_open(path, 0, 0666);
		if (!f)
			return name;
		vfs_close(f);
	}
}

bool game_base_proc_t::store_progress()
{
	bool stored = true;
	if (game_module->state->field_2a770) {
		if (game_module->state->name[0] && !name_asked) {
			stored = sub_e1930(false);
			sub_e0ae0(mode_after);
		} else {
			cmd_execute("ui s:mt name:dialog:ui_hdl_newgame ui/scripts/scr_name.sc");
			stored = false;
		}
	} else {
		sub_e0ae0(mode_after);
	}
	name_asked = false;
	return stored;
}

bool game_base_proc_t::sub_e1930(bool force)
{
	game_state_t *state = game_module->state;
	bool stored = true;
	int part = 0;
	int episode = game_module->sub_e9240(world, &part, 0);
	if (world) {
		if (state->finished[state->difficulty][episode][part] && !force) {
			stored = state->save(1);
		} else {
			char map[7];
			v_strncpy(map, world->name, 6);
			map[6] = 0;
			state->remove_maps(map);
			if (force)
				stored = state->save(5);
			else
				stored = state->save(3);
		}
	}
	return stored;
}

void game_base_proc_t::sub_e1a00(entity_proc_t *map, void *file)
{
	void *f = file;
	if (!map) {
		for (vptrlist_t::node_t *node = maps.get_first(); node; node = node->next)
			sub_e1a00((entity_proc_t *)node->ptr, file);
		return;
	}
	message("saving %s state...", map->name);
	if (!file) {
		char path[64];
		void *dir = vfs_open(map_dir, 0, 0666);
		if (!dir)
			vfs_mkdir(map_dir, 0777);
		else
			vfs_close(dir);
		sprintf(path, "%s/%s.msv", map_dir, map->name);
		strlwr(path);
		f = vfs_open(path, 0x101, 0666);
	}
	if (f)
		srv_gs_store(map, f);
	if (!file)
		vfs_close(f);
}

entity_proc_t *game_base_proc_t::server_load(const char *name, void *file)
{
	entity_proc_t *map = 0;
	if (file) {
		message("server_load('%s', 0x%x) : restoring from provided file...", name, file);
		map = spawn_allocate_server();
		if (map) {
			srv_gs_restore(map, file);
			if (!paused)
				map->flags |= 8;
			message("server_load('%s', 0x%x) : restored from provided file. [n: '%s' w: '%s']", name, file, map->name, map->unk_3f8);
		}
	} else if (name) {
		char path[64];
		sprintf(path, "%s/%s.msv", map_dir, name);
		strlwr(path);
		void *f = vfs_open(path, 0, 0666);
		if (f) {
			message("server_load('%s', 0x%x) : restoring from saved file...", name, file);
			map = spawn_allocate_server();
			if (map) {
				srv_gs_restore(map, f);
				if (!paused)
					map->flags |= 8;
				message("server_load('%s', 0x%x) : restored from saved file. [n: '%s' w: '%s']", name, file, map->name, map->unk_3f8);
			}
			vfs_close(f);
		} else {
			message("server_load('%s', 0x%x) : loading.", name, file);
			map = spawn_allocate_world(name);
			if (map)
				message("server_load('%s', 0x%x) : loaded. [n: '%s' w: '%s']", name, file, map->name, map->unk_3f8);
			else
				message("server_load('%s', 0x%x) : unable to load!", name, file);
		}
	}
	if (map) {
		maps.append(map);
		spawn_update_master_list();
		((map_proc_t *)map)->add_user();
		lock();
	}
	return map;
}

void game_base_proc_t::reload_map()
{
	dstring_t name;
	if (world) {
		message("restoring '%s'...", world->name);
		name.set(world->name);
		if (wm_get_object(0)) {
			wm_hide(0);
			wm_close(0);
		}
		for (vptrlist_t::node_t *node = maps.get_first(); node; node = node->next) {
			if (world == node->ptr) {
				maps.remove_pos(node);
				entity_proc_t *map = world;
				spawn_deallocate_world(map);
				unlock();
				break;
			}
		}
		set_world((entity_proc_t *)world_alloc(name.get_text()));
		if (world) {
			field_534 = 0;
			sub_e4a20(true);
		}
	}
}

entity_proc_t *game_base_proc_t::spawn_map(int mode, const char *name)
{
	vf_10(0);
	rend_hw_flush();
	cmd_execute("ui h game_view");
	cmd_execute("ui h menu_nuke:back");
	stop_theme();
	nuke_start();
	entity_proc_t *map = (entity_proc_t *)world_alloc(name);
	if (map) {
		set_world(map);
		field_534 = 0;
		sub_e0ae0(7);
		sub_e4a20(true);
		game_module->sub_e8ef0(false);
		game_module->sub_e8da0("@@i_f1help@@", 20.0f);
	} else {
		error("error spawning map %s:%d", name, mode);
	}
	return world;
}

void game_base_proc_t::enter_map()
{
	if (!world)
		return;
	switch (field_534) {
	case 0:
		if (unk_f0) {
			message("requesting disconnect from [%s] ...", unk_f0->name);
			spawn_disconnect_world(unk_f0);
			unk_f0 = 0;
		}
		field_534++;
		break;
	case 1:
		spawn_update_master_list();
		game_module->sub_e7f10(0, 0, 0);
		game_module->sub_e7f30(0);
		if (game_module->sub_e7020(world) && !game_module->sub_e7020(world)->recordable)
			sub_e35c0();
		spawn_search("s=%d?t=%d", world->sid, 0x400);
		if (!spawn_search_get())
			sub_e0ae0(6);
		spawn_search_stop();
		field_534++;
		break;
	case 2: {
		if (game_module->state->field_1c4 > 0.0f)
			game_module->state->stats.have_weapon[7] = true;
		for (char *name = kept_maps; name && *name; name += strlen(name) + 1) {
			bool loaded = false;
			for (vptrlist_t::node_t *node = maps.get_first(); node && !loaded; node = node->next) {
				if (!strcmp(((entity_proc_t *)node->ptr)->name, name))
					loaded = true;
			}
			if (!loaded)
				world_alloc(name);
		}
		memset(kept_maps, 0, sizeof(kept_maps));
		precache(world);
		field_534++;
		break;
	}
	case 3:
		if (spawn_updated()) {
			spawn_search("s=%d?t=%d?g=%d", world->sid, 2, 0x100);
			entity_t *player = spawn_search_get();
			if (!player && maps_asleep) {
				if (!paused)
					sub_e0ae0(7);
				sub_e4a20(false);
			}
			spawn_search_stop();
			message("requesting connection to [%s] ...", world->name);
			if (!spawn_try_connect_world(world->name)) {
				message("  failed.");
				vptrlist_t::node_t *node = get_first(&maps);
				vdatalist_t::node_t *master = get_first(spawn_get_master_world_list());
				message("   Game Servers:");
				for (; node; node = node->next) {
					entity_proc_t *map = (entity_proc_t *)node->ptr;
					message("    active server [%08X:%08X] - %02d:%02d - '%s'", node, map, map->state, map->pending_signal, map->name);
				}
				message("   Master Servers:");
				for (; master; master = master->next)
					message("    '%s'", vdatalist_t::get_data(master));
				spawn_update_master_list();
			} else {
				unk_f0 = world;
				if (player) {
					message("connected. attaching to existing avatar...");
					unk_530 = 0;
					field_534++;
				} else {
					message("connected. requesting avatar spawn...");
					unk_530 = srv_spawn_request(world, "scripts/player.sc", "player");
					field_534++;
				}
			}
		}
		break;
	case 4: {
		actor_player_e *player;
		if (unk_530) {
			player = (actor_player_e *)srv_spawn_confirm(world, unk_530);
		} else {
			spawn_search("s=%d?t=%d?g=%d", world->sid, 2, 0x100);
			player = (actor_player_e *)spawn_search_get();
			spawn_search_stop();
		}
		if (player) {
			message("avatar spawned. spawning camera and attaching client view...");
			field_534++;
			unk_530 = 0;
			actor_camera_e *camera = (actor_camera_e *)srv_spawn_script(world, "scripts/camera.sc", "camera");
			if (camera) {
				player->field_b38 = player->mass.r_position * -1.0f;
				player->vf_140();
				camera->sub_8d590(player);
				camera->c_handler();
				if (wm_get_object(0)) {
					wm_hide(0);
					wm_close(0);
				}
				wm_create(0, 0);
				sub_e55d0(camera);
				wm_input(0, player);
				wm_profile(0, 0);
				wm_hide(0);
			} else {
				error("error spawning camera entity.");
				vf_10(0);
			}
		}
		break;
	}
	case 5:
		skmod_flush_models();
		game_module->sub_e6cf0(0)->unload_anim_sets(false);
		field_534++;
		break;
	case 6:
		if (!field_568)
			show_view(true);
		wm_show(0);
		game_module->sub_e7170(1.0f, false, false);
		field_534++;
		break;
	case 7:
		if (!unk_558) {
			sub_e4a20(false);
			unk_558 = false;
		}
		if (world) {
			spawn_search("s=%d?t=%d?Y=%d", world->sid, 0x200000, 2);
			for (entity_t *e = spawn_search_get(); e; e = spawn_search_get())
				((class_137000 *)e)->vf_95();
			spawn_search_stop();
		}
		field_534++;
		break;
	case 8:
		if (field_568) {
			if (paused) {
				srv_dm_play_sethandle(world, field_568);
			} else {
				sub_e1a00(world, field_568);
				srv_dm_store_sethandle(world, field_568);
			}
		}
		field_534 = 0xff;
		break;
	case 0xff:
		return;
	}
}

entity_proc_t *game_base_proc_t::sub_e2520(int mode, const char *name)
{
	entity_proc_t *map = 0;
	if (field_568 && world) {
		if (paused)
			srv_dm_play_sethandle(world, 0);
		else
			srv_dm_store_sethandle(world, 0);
	}
	if (paused) {
		map = server_load(0, field_568);
	} else {
		for (vptrlist_t::node_t *node = maps.get_first(); node; node = node->next) {
			entity_proc_t *m = (entity_proc_t *)node->ptr;
			if (!strcmp(m->name, name))
				map = m;
		}
		if (!map)
			map = (entity_proc_t *)world_alloc(name);
	}
	if (map) {
		set_world(map);
		if (wm_get_object(0)) {
			wm_hide(0);
			wm_close(0);
		}
		field_534 = 0;
	}
	return map;
}

entity_proc_t *game_base_proc_t::load_game(int a1, const char *name, int episode, int part, int difficulty, bool restart, bool quick)
{
	game_state_t *state = game_module->state;
	entity_proc_t *map = 0;
	game_state_t saved;
	game_state_t old;
	int new_episode = -1;
	int new_part = -1;
	bool loaded = true;
	old = *state;
	memset(saved.name, 0, sizeof(saved.name));
	v_strncpy(saved.name, name, sizeof(saved.name));
	saved.picture[0] = 0;
	if (!saved.load(0)) {
		error("unable to load game '%s'", saved.name);
		return 0;
	}
	memset(saved.name, 0, sizeof(saved.name));
	v_strncpy(saved.name, name, sizeof(saved.name));
	int next_episode, next_part;
	saved.get_next_part(&next_episode, &next_part, -1, -1);
	new_episode = episode > -1 ? episode : next_episode;
	new_part = part > -1 ? part : next_part;
	if (new_episode > -1 && new_part > -1) {
		int skill = difficulty;
		if (skill < 0 || skill > 2) {
			for (skill = saved.difficulty; skill < 2; skill++) {
				if (!saved.is_finished(skill))
					break;
			}
		}
		if (!saved.is_skill_open(skill)) {
			error("difficulty %d not enabled", skill);
			return 0;
		}
		def_pool_t *defs = game_module->sub_e6d10(5);
		if (!defs) {
			error("error reading episode info");
			return 0;
		}
		def_obj_t *def = defs->find("episode", new_episode);
		if (!def) {
			error("episode %02d not valid", new_episode + 1);
			return 0;
		}
		vf_10(0);
		game_module->state->remove_maps(0);
		memset(state->name, 0, sizeof(state->name));
		v_strncpy(state->name, name, sizeof(state->name));
		sprintf(state->picture, "%s/game_cur.bmp", map_dir);
		const char *map_name;
		restart |= saved.finished[skill][new_episode][new_part];
		if (!restart || quick) {
			if (quick)
				loaded = state->load(5);
			else
				loaded = state->load(3);
			if (quick && loaded && state->checkpoint_map[0]) {
				map_name = state->checkpoint_map;
				restart = false;
			} else {
				int map_part;
				int map_episode = game_module->sub_e9270(state->checkpoint_map, &map_part, 0);
				if (loaded && map_episode == new_episode && map_part == new_part && state->checkpoint_map[0])
					map_name = state->checkpoint_map;
				else
					restart = true;
			}
		}
		if (restart) {
			state->load(1);
			state->checkpoint_map[0] = 0;
			state->checkpoint_name[0] = 0;
			state->checkpoint_track = -1;
			map_name = def->get_value("part", new_part);
		}
		if (!quick || !loaded)
			state->difficulty = skill;
		if (restart) {
			state->stats.init(skill, new_episode, new_part);
			saved.get_current_part(&new_episode, &new_part, new_episode, new_part);
			if (new_episode + new_part >= 0)
				state->stats.take_equipment(saved.results[skill][new_episode][new_part]);
		} else {
			state->stats = state->field_22278;
		}
		map = spawn_map(0, map_name);
		if (map) {
			state->field_2a770 = true;
			state->field_2a774 = -1;
		} else {
			game_state_t *current = game_module->state;
			*current = old;
			error("could not load map '%s'", map_name);
		}
	} else {
		error("episode part is inaccessable for specified game");
	}
	return map;
}

entity_proc_t *game_base_proc_t::new_episode(int mode, int skill)
{
	def_pool_t *defs = game_module->sub_e6d10(5);
	def_obj_t *episode = defs ? defs->find("episode", 0) : 0;
	entity_proc_t *map = 0;
	if (episode) {
		vf_10(0);
		game_module->state->remove_maps(0);
		game_module->state->reset(skill);
		map = spawn_map(0, episode->get_value("part", 0));
		game_module->state->field_2a770 = true;
	}
	return map;
}

void game_base_proc_t::record(int mode, const char *name)
{
	char path[256];
	if (world && game_module->sub_e7060(world)) {
		if (game_module->sub_e7020(world) && !game_module->sub_e7020(world)->recordable) {
			error("this map cannot be recorded");
			return;
		}
		sub_e35c0();
		sprintf(path, "demo/%s.dem", name);
		vfs_unlink(path);
		field_568 = vfs_open(path, 0x101, 0666);
		if (field_568) {
			message("recording to '%s'....", path);
			vfs_write(field_568, &version_major, sizeof(int));
			vfs_write(field_568, &version_minor, sizeof(int));
			vfs_write(field_568, &version_build, sizeof(int));
			vfs_write(field_568, &state_version, sizeof(int));
			game_module->state->write(field_568, 0);
			sub_e1a00(world, field_568);
			srv_dm_store_sethandle(world, field_568);
		}
	} else {
		error("must be playing game to record demo");
	}
}

entity_proc_t *game_base_proc_t::play(int mode, const char *name)
{
	char path[256];
	int major, minor, build, version;
	sub_e35c0();
	vf_10(0);
	game_module->state->remove_maps(0);
	sprintf(path, "demo/%s.dem", name);
	field_568 = vfs_open(path, 0, 0666);
	if (field_568) {
		vfs_read(field_568, &major, sizeof(int));
		vfs_read(field_568, &minor, sizeof(int));
		vfs_read(field_568, &build, sizeof(int));
		vfs_read(field_568, &version, sizeof(int));
		if (version != state_version) {
			message("cannot play demo! ('%s' version:%d) [expected version:%d]", path, version, state_version);
			sub_e35c0();
			return 0;
		}
		message("playing demo from '%s'....", path);
		paused = true;
		game_module->state->read(field_568, 0);
		entity_proc_t *map = server_load(0, field_568);
		if (map) {
			set_world(map);
			field_534 = 0;
			game_module->state->field_2a770 = false;
		}
	} else {
		error("request_play: '%' not found", path);
		paused = false;
	}
	return 0;
}

void game_base_proc_t::leave_map(int mode)
{
	if (world) {
		field_5b4 = 0.0f;
		if (field_568) {
			sub_e0ae0(6);
			sub_e35c0();
			vf_10(0);
		} else {
			sub_e0ae0(8);
			set_mode_after(6);
		}
	} else {
		message("no server to exit");
	}
}

void game_base_proc_t::sub_e33e0(const hbmp_t *picture)
{
	map_settings_e *settings = game_module->sub_e7020(world);
	actor_player_e *player = game_module->sub_e7060(world);
	actor_camera_e *camera = game_module->sub_e70e0(world);	// not used, but the call is in the original
	game_state_t *state = game_module->state;
	entity_t *e;
	spawn_search("s=%d?t=%d", world->sid, 0x400);
	while ((e = spawn_search_get()) != 0) {
		if (!strncmp(checkpoint_prefix, e->name, strlen(checkpoint_prefix)))
			srv_kill(world, e);
	}
	spawn_search_stop();
	object_e *start = (object_e *)srv_spawn_entity(world, classname_player_start, 0);
	if (start) {
		sprintf(start->name, "%s_%05.05f", checkpoint_prefix, get_server_time(world));
		start->mass.r_position = player->mass.r_position;
		start->mass.c_rotation = player->mass.c_rotation;
		start->set_transforms_dirty();
		start->update_transforms();
		start->init();
		player->vf_145(start->server->name, start->name);
		game_module->game->sub_e1a00(0, 0);
	}
	if (state->field_2a770) {
		if (state->name[0] && !name_asked) {
			sub_e1930(true);
		} else {
			sub_e0ae0(8);
			set_mode_after(mode);
		}
	}
}

void game_base_proc_t::sub_e35c0()
{
	if (field_568) {
		message("demo complete.");
		if (world && (srv_dm_play_gethandle(world) || srv_dm_store_gethandle(world))) {
			if (paused)
				srv_dm_play_sethandle(world, 0);
			else
				srv_dm_store_sethandle(world, 0);
		}
		vfs_close(field_568);
	}
	field_568 = 0;
	paused = false;
}

void game_base_proc_t::next_demo(bool advance, bool a2)
{
	cvar_t *demo = cvar_get("g_demo");
	char command[256] = {0};
	char path[256] = {0};
	int tries = 0;
	bool no_screen = false;
	if (map_name.get_length() > 0) {
		error("cannot play demo while requesting map '%s'", map_name);	// the string object itself goes through the "..."; get_text() gives another copy in the registers
		return;
	}
	if (demo) {
		int n = atoi(demo->value);
		if (n > -1) {
			if (advance) {
				void *f;
				n++;
				do {
					if (tries > 1)
						break;
					sprintf(path, "demo/%s.dem", "demo%03d");
					sprintf(command, path, n);
					f = vfs_open(command, 0, 0666);
					if (f) {
						int version;
						vfs_read(f, &version, sizeof(int));
						vfs_read(f, &version, sizeof(int));
						vfs_read(f, &version, sizeof(int));
						vfs_read(f, &version, sizeof(int));
						vfs_close(f);
						if (version == state_version) {
							sprintf(command, "%d", n);
							demo->set(command);
							sprintf(path, "play %s", "demo%03d");
							sprintf(command, path, n);
						} else {
							f = 0;
							command[0] = 0;
						}
					} else {
						n = 0;
						command[0] = 0;
					}
					tries++;
				} while (!f);
			} else {
				strcpy(command, unk_570.get_text());
				no_screen = true;
			}
			if (command[0]) {
				sprintf(path, "%s %d %d", command, no_screen, a2);
				cmd_execute(path);
				unk_570.set(command);
			}
		}
	}
}

server_t *game_base_proc_t::world_alloc(const char *name)
{
	entity_proc_t *map = 0;
	message("world_alloc('%s') : begin", name);
	vptrlist_t::node_t *node = maps.get_first();
	if (node) {
		while (1) {
			entity_proc_t *m = (entity_proc_t *)node->ptr;
			message("world_alloc('%s') : checking '%s'", name, m->name);
			if (!stricmp(m->name, name)) {
				map = m;
				break;
			}
			node = node->next;
			if (!node)
				break;
		}
	}
	if (!map) {
		map = server_load(name, 0);
	} else {
		message("world_alloc('%s') : referencing existing instance.", name);
		((map_proc_t *)map)->add_user();
		lock();
	}
	if (map)
		message("world_alloc('%s') : allocated. [n:'%s' w:'%s']", name, map->name, map->unk_3f8);
	else
		message("world_alloc('%s') : not allocated!", name);
	return (server_t *)map;
}

void game_base_proc_t::sub_e3970(entity_proc_t *map, bool a2)
{
	if (a2) {
		for (vptrlist_t::node_t *node = maps.get_first(); node; node = node->next) {
			entity_proc_t *m = (entity_proc_t *)node->ptr;
			if (!(m->flags & 0x10) && m != map)
				old_maps.append(m);
		}
	} else {
		old_maps.append(map);
	}
}

void game_base_proc_t::world_free(server_t *world)
{
	entity_proc_t *map = (entity_proc_t *)world;
	if (map == unk_f0) {
		spawn_disconnect_world(map);
		unk_f0 = 0;
	}
	((map_proc_t *)map)->remove_user();
	for (vptrlist_t::node_t *node = maps.get_first(); node; node = node->next) {
		entity_proc_t *m = (entity_proc_t *)node->ptr;
		if (!strcmp(m->name, map->name)) {
			if (*((map_proc_t *)m)->get_users() <= 0) {
				if (next_mode != 6 && !paused)
					sub_e1a00(m, 0);
				if (wm_get_object(0) && wm_get_object(0)->server == m) {
					wm_hide(0);
					wm_close(0);
				}
				process_wakeup(m);
				spawn_deallocate_world(m);
				maps.remove_pos(node);
				spawn_update_master_list();
			}
			break;
		}
	}
	unlock();
}

void game_base_proc_t::vf_10(entity_proc_t *keep)
{
	if (!keep)
		sub_e35c0();
	vptrlist_t::node_t *node = maps.get_first();
	while (node) {
		entity_proc_t *map = (entity_proc_t *)node->ptr;
		node = node->next;
		if (map != keep && !(map->flags & 0x10))
			world_free((server_t *)map);
	}
	if (!keep && wm_get_object(0))
		wm_close(0);
	set_world(keep);
}

void game_base_proc_t::cmd_map()
{
	char path[256];
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc < 2) {
		if (world)
			message("current map: %s", world->name);
		else
			message("current map: [NONE]");
		return;
	}
	const char *name = argv[1];
	strlwr((char *)name);
	strcpy(path, "maps/");
	strcat(path, name);
	void *f = vfs_open(path, 0, 0666);
	if (f) {
		vfs_close(f);
		map_name.set(name);
		if (argc >= 3)
			map_difficulty = __max(0, __min(2, atoi(argv[2])));
		else
			map_difficulty = 1;
		cmd_execute("ui h console:system_01");
	} else {
		error("map '%s' was not found.", name);
	}
}

void game_base_proc_t::cmd_load()
{
	int episode = -1;
	int part = -1;
	int difficulty = -1;
	bool restart = false;
	bool quick = false;
	int i;
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc >= 2 && argc <= 6) {
		for (i = 2; i < argc; i++)
			restart |= argv[i][0] == 'r' || argv[i][0] == 'R';
		for (i = 2; i < argc; i++)
			quick |= argv[i][0] == 'q' || argv[i][0] == 'Q';
		const char *name = argv[1];
		if (argc >= 3 && argv[2][0] >= '0' && argv[2][0] <= '9')
			episode = v_atoi(argv[2]);
		if (argc >= 4 && argv[3][0] >= '0' && argv[3][0] <= '9')
			part = v_atoi(argv[3]);
		if (argc >= 5 && argv[4][0] >= '0' && argv[4][0] <= '9')
			difficulty = v_atoi(argv[4]);
		start_game(1, 0, true, false, name, difficulty, episode, part, restart, quick);
	} else {
		error("usage: load game_name [e#] [p#] [diff#] [r:restart] [q:quick]");
	}
}

void game_base_proc_t::cmd_new()
{
	int difficulty = 1;
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc > 2) {
		error("usage: new [difficulty = 1]");
		return;
	}
	if (argc >= 2) {
		difficulty = v_atoi(argv[1]);
		if (difficulty > 2)
			difficulty = 2;
		else if (difficulty < 0)
			difficulty = 0;
		else
			difficulty = __min(2, difficulty);
	}
	start_game(3, 0, true, false, "", difficulty, -1, -1, 0, 0);
}

void game_base_proc_t::cmd_record()
{
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc != 2) {
		error("usage: record demoname");
		return;
	}
	if (!world) {
		error("must be playing a game to record");
		return;
	}
	record(0, argv[1]);
}

void game_base_proc_t::cmd_play()
{
	bool no_screen = false;
	bool wait = false;
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc > 2)
		no_screen = v_atoi(argv[2]) != 0;
	if (argc > 3)
		wait = v_atoi(argv[3]) != 0;
	if (argc >= 2 && argc <= 4) {
		start_game(2, 0, !no_screen, wait, argv[1], -1, -1, -1, 0, 0);
		if (argc == 2)
			cmd_execute("ui h console:system_01");
	} else {
		error("usage: play demoname [no-load-screen?] [paused?]");
	}
}

void game_base_proc_t::cmd_exit()
{
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	int a = 0;
	if (argc >= 1 && argc <= 2) {
		if (argc == 2)
			a = v_atoi(argv[1]);
		leave_map(a);
	} else {
		error("exit: wrong parameter count");
	}
}

void game_base_proc_t::cmd_give()
{
	entity_t *player;
	if (world && (spawn_search("s=%d?t=%d?Y=%d", world->sid, 2, 0x100), player = spawn_search_get(), spawn_search_stop(), player)) {
		int argc = cmd_argc();
		const char **argv = cmd_argv();
		if (argc > 2)
			((actor_player_e *)player)->vf_148(argv[1], argv[2]);
		else if (argc > 1)
			((actor_player_e *)player)->vf_148(argv[1], 0);
		else
			error("give: expects item name");
	} else {
		message("give: no player to give to");
	}
	if (!game_module->state->unk_24[game_module->state->difficulty]) {
		game_module->state->unk_24[game_module->state->difficulty] = true;
		game_module->game->cheat_message();
	}
}

void game_base_proc_t::cmd_pause()
{
	actor_camera_e *camera = game_module->sub_e70e0(world);
	if (!maps_asleep) {
		sub_e4a20(true);
		if (wm_get_object(0) == camera && camera) {
			object_e *target = camera->field_b34;
			if (target && (target->type & 2) && (target->type_user & 0x100))
				cmd_execute("camera camera");
		}
	} else {
		sub_e4a20(false);
		if (wm_get_object(0) == camera && camera && camera->field_b34 == camera)
			cmd_execute("camera player");
	}
}

void game_base_proc_t::cmd_escape()
{
	if (mode == 4 || mode == 6 || mode == 10 || mode == 8 || mode == 9) {
		if (!close_top() && world && mode == 10) {
			sub_e0ae0(7);
			sub_e4a20(false);
			if (field_5b4 <= 0.0f)
				show_view(false);
			else
				cmd_execute("ui s menu_credits2:screen:ui_hdl_credits ui/scripts/scr_credits2.sc");
		}
	} else if (mode == 7) {
		int part;
		int episode = game_module->sub_e9240(world, &part, 0);
		if (field_5b4 <= 0.0f && !game_module->state->finished[game_module->state->difficulty][episode][part]) {
			save_picture();
			unk_562 = true;
		} else {
			menu_command.set(main_menu_command);
			sub_e0ae0(10);
		}
	}
}

void game_base_proc_t::cmd_skip()
{
	if (mode == 7 && !field_568 && world) {
		if (skipable_script)
			skipable_script->send_skip();
		skipable_script = 0;
	}
}

void game_base_proc_t::cmd_help()
{
	if (mode == 7) {
		menu_command.set("ui s menu_help:screen:ui_hdl_help ui/scripts/scr_help.sc");
		sub_e0ae0(10);
	} else if (mode == 10) {
		cmd_execute("ui h menu_help:screen");
		sub_e0ae0(7);
		sub_e4a20(false);
		show_view(false);
	}
}

void game_base_proc_t::cmd_save(bool ask)
{
	map_settings_e *settings = game_module->sub_e7020(world);
	actor_player_e *player = game_module->sub_e7060(world);
	actor_camera_e *camera = game_module->sub_e70e0(world);	// not used, but the call is in the original
	game_state_t *state = game_module->state;
	bool possible = true;
	if (mode != 7 || field_568 || !player)
		possible = false;
	if (settings && !settings->recordable)
		possible = false;
	if (game_module->letterbox_count > 0)
		possible = false;
	if (!player || !player->sub_7f030())
		possible = false;
	if (wm_get_input(0) == player && possible) {
		int part;
		int episode = game_module->sub_e9240(world, &part, 0);
		if (mode == 7 && !state->finished[state->difficulty][episode][part]) {
			save_picture();
			unk_563 = true;
		} else {
			sub_e33e0(0);
		}
		name_asked = ask;
	} else {
		game_module->sub_e8da0("@@i_cannot_save@@", 3.0f);
		message("cannot quick-save at this time");
	}
}

void game_base_proc_t::cmd_quickload()
{
	actor_player_e *player = game_module->sub_e7060(world);
	bool possible = true;
	bool sure = false;
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc > 1)
		sure = v_atoi(argv[1]) != 0;
	if (!player || player->field_ec0)
		possible = false;
	if ((mode == 9 || mode == 7) && !field_568 && possible) {
		if (sure) {
			game_state_t *state = game_module->state;
			if (state->unk_2a778) {
				char command[256];
				sprintf(command, "load \"%s\" q", state->name);
				cmd_execute(command);
			} else {
				player->sub_7a300(false);
			}
			game_module->sub_e8da0("@@i_prgrestored@@", 3.0f);
		} else {
			ask("@@i_sure_load@@", "@@i_yes@@", "@@i_no@@", "quickload 1", "", "F9", 7);
		}
	} else {
		game_module->sub_e8da0("@@i_cannot_load@@", 3.0f);
		message("cannot quick-load at this time");
	}
}

void game_base_proc_t::cmd_restart()
{
	map_settings_e *settings = game_module->sub_e7020(world);
	game_state_t *state = game_module->state;
	bool sure = false;
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc > 1)
		sure = v_atoi(argv[1]) != 0;
	int part;
	int episode = game_module->sub_e9240(world, &part, 0);
	if (restart_game || ((mode == 9 || mode == 7) && !paused && state->field_2a770 && settings)) {
		restart_game = false;
		if (state->name[0]) {
			if (sure) {
				char command[64];
				sprintf(command, "load \"%s\" %d %d %d r", state->name, episode, part, state->difficulty);
				cmd_execute(command);
			} else {
				ask("@@i_restart@@", "@@i_yes@@", "@@i_no@@", "restart 1", "", "F10", 7);
			}
		} else {
			sub_e0ae0(8);
			set_mode_after(mode);
			restart_game = true;
		}
	} else {
		message("cannot restart level at this time");
	}
}

void game_base_proc_t::cmd_screenshot()
{
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	shot_name.set("");
	shot_width = -1;
	shot_height = -1;
	if (argc > 1) {
		if (argc > 2)
			shot_width = v_atoi(argv[1]);
		if (argc > 3)
			shot_height = v_atoi(argv[2]);
		shot_name.set(argv[3]);
	}
	rend_screen_capture(picture_taken);
}

void game_base_proc_t::cmd_credits()
{
	if (mode == 7) {
		cmd_execute("ui s menu_credits2:screen:ui_hdl_credits ui/scripts/scr_credits2.sc");
		field_5b4 = sys_get_time();
	}
}

void game_base_proc_t::cmd_nuke_crash()
{
	ui_window_e *window = ui_wget("back", "menu_nuke", 0);
	if (window && window->handler_entity)
		((ui_hdl_nuke_e *)window->handler_entity)->start();
}

void game_base_proc_t::cmd_camera()
{
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc >= 2) {
		actor_camera_e *camera = 0;
		object_e *target = 0;
		sys_get_timedelta(&game_module->game->timer);
		if (world) {
			spawn_search("s=%d?t=%d?Y=%d", world->sid, 2, 0x200);
			camera = (actor_camera_e *)spawn_search_get();
			spawn_search_stop();
			spawn_search("s=%d?t=%d?n=%s", world->sid, 2, argv[1]);
			target = (object_e *)spawn_search_get();
			spawn_search_stop();
		}
		if (camera && target) {
			wm_input(0, target);
			camera->sub_8d590((class_137000 *)target);
			if (target->type_user & 0x100)
				sub_e55d0(camera);
			else
				sub_e55d0(target);
			if (!game_module->state->unk_24[game_module->state->difficulty]) {
				game_module->state->unk_24[game_module->state->difficulty] = true;
				game_module->game->cheat_message();
			}
			if (stricmp(argv[1], "player"))
				inp_set_mouse_state(1);
			else
				inp_set_mouse_state(0);
		} else if (!camera) {
			error("camera: could not find camera");
		} else {
			error("camera: could not find '%s'", argv[1]);
		}
	} else {
		error("camera: expects new camera entity name");
	}
}

void game_base_proc_t::sub_e4a20(bool a1)
{
	for (vptrlist_t::node_t *node = maps.get_first(); node; node = node->next) {
		if (a1)
			process_sleep((vprocess_t *)node->ptr);
		else
			process_wakeup((vprocess_t *)node->ptr);
	}
	if (maps.get_count() > 0 || !a1)
		maps_asleep = a1;
}

void game_base_proc_t::show_panel()
{
	ui_process_t *ui = (ui_process_t *)process_get("__ui_proc");
	if (ui)
		ui->show_panel(0);
}

void game_base_proc_t::hide_panel()
{
	ui_process_t *ui = (ui_process_t *)process_get("__ui_proc");
	if (ui)
		ui->hide_panel(0);
}

void game_base_proc_t::cmd_letterbox()
{
	int argc = cmd_argc();
	const char **argv = cmd_argv();
	if (argc >= 2) {
		if (v_atoi(argv[1]) > 0)
			game_module->sub_e7d00();
		else
			game_module->sub_e7d70();
	}
}

void game_base_proc_t::cmd_overkill()
{
	game_state_t *state = game_module->state;
	if (world && !paused) {
		spawn_search("s=%d?t=%d?g=%d", world->sid, 2, 0x20);
		for (entity_t *e = spawn_search_get(); e; e = spawn_search_get())
			srv_kill(e->server, e);
		spawn_search_stop();
		if (!state->unk_24[game_module->state->difficulty]) {
			state->unk_24[game_module->state->difficulty] = true;
			cheat_message();
		}
		message("all monsters killed off.");
	} else {
		message("cannot kill any monsters now.");
	}
}

void game_base_proc_t::precache(entity_proc_t *map)
{
	char script[1024] = {0};
	vptrlist_t list;
	int i;
	list.init_mm(16, &game_module->mm);
	for (i = 0; i < 256; i++) {
		material_t *data = material_get_data(i);
		game_material_t *material = (game_material_t *)data;
		bool found = false;
		for (vptrlist_t::node_t *node = list.get_first(); !found && node; node = node->next) {
			if (node->ptr == material)
				found = true;
		}
		if (!found) {
			material->precache(map);
			list.append(material);
		}
	}
	list.remove_all();
	def_pool_t *defs = game_module->sub_e6d10(0);
	if (defs) {
		for (i = 0; i < 10; i++) {
			def_obj_t *def = defs->find("weap", i);
			if (def)
				v_strncpy(script, def->get_value("script", -1), sizeof(script));
			if (game_module->state->stats.have_weapon[i]) {
				entity_t *weapon = srv_spawn_script(map, script, "weapon-precache");
				if (weapon) {
					((class_130c50 *)weapon)->vf_128();
					srv_kill(map, weapon);
				}
			}
		}
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(map, classname_actor_debris, 0);
	debris->sub_655b0("brick");
	debris->init();
	debris->precache_type("brick", true);
	srv_kill(map, debris);
	precache_item("scripts/particles/damage_blood.sc");
	precache_item("shaders/particles/blood_drop.shd");
	snd_delete(snd_new("sounds/e01/other/bullet_thud.ogg", 1, (entity_proc_t *)-1));
	precache_item("scripts/particles/damage_puss.sc");
	precache_item("shaders/particles/puss_drop.shd");
	precache_item("scripts/particles/damage_sparks.sc");
	precache_item("shaders/particles/spark.shd");
	snd_delete(snd_new("sounds/e01/other/bullet_tink.ogg", 1, (entity_proc_t *)-1));
	precache_item("shaders/effects/arrow.shd");
	precache_item("shaders/effects/arrow_ground.shd");
	precache_item("ui/shd_global/frame_corner.shd");
	precache_item("ui/shd_global/frame_fill.shd");
	precache_item("ui/shd_global/frame_horz.shd");
	precache_item("ui/shd_global/frame_vert.shd");
	precache_item("fonts/help.shd");
	precache_explosions(map);
	precache_damage_effect(map, 7);
	precache_damage_effect(map, 4);
	precache_damage_effect(map, 8);
	precache_damage_effect(map, 3);
}

void game_base_proc_t::show_view(bool always)
{
	if (!field_568) {
		cmd_execute("ui h menu_main:screen");
		cmd_execute("ui h menu_nuke:back");
		if (restore_view || always) {
			cmd_execute("ui s:l game_view:screen:ui_hdl_hud ui/scripts/scr_hud.sc");
			show_map_info();
			restore_view = false;
		}
	}
}

void game_base_proc_t::show_nuke()
{
	cmd_execute("ui s:f menu_nuke:back:ui_hdl_nuke ui/scripts/scr_nuke.sc");
}

void game_base_proc_t::show_menu(bool always)
{
	ui_window_e *screen = ui_wget("screen", 0, 1);
	show_nuke();
	if (mode == 7) {
		ui_window_e *view = ui_wget("screen", "game_view", 0);
		restore_view = view ? view->is_visible() : false;
	}
	if (always || !screen || !screen->is_visible() || field_5b4 > 0.0f || (screen->is_visible() && !strcmp(screen->name, "game_view")))
		cmd_execute(menu_command.get_text());
	else if (mode == 6)
		ui_worder(screen, 0);
	inp_set_mouse_state(0);
	show_panel();
}

void game_base_proc_t::save_picture()
{
	char command[1024];
	sprintf(command, "screenshot 128 64 \"%s\"", game_module->state->picture);
	cmd_execute(command);
}

int game_base_proc_t::nuke_state(bool *visible, bool *ready)
{
	ui_window_e *window = ui_wget("back", "menu_nuke", 0);
	if (window) {
		ui_hdl_nuke_e *nuke = (ui_hdl_nuke_e *)window->handler_entity;
		if (visible)
			*visible = window->is_visible();
		if (nuke) {
			if (ready)
				*ready = nuke->started;
			return nuke->state;
		}
	}
	return -1;
}

void game_base_proc_t::nuke_done()
{
	ui_window_e *window = ui_wget("back", "menu_nuke", 0);
	if (window && window->handler_entity)
		((ui_hdl_nuke_e *)window->handler_entity)->close();
}

void game_base_proc_t::nuke_start()
{
	ui_window_e *window = ui_wget("back", "menu_nuke", 0);
	if (window && window->handler_entity)
		((ui_hdl_nuke_e *)window->handler_entity)->stop();
}

void game_base_proc_t::show_map_info()
{
	ui_window_e *view = ui_wget("screen", "game_view", 0);
	map_settings_e *settings = game_module->sub_e7020(world);
	if (view) {
		((ui_hdl_hud_e *)view->handler_entity)->sub_a1350();
		((ui_hdl_hud_e *)view->handler_entity)->sub_a12e0(world->name, 0);
		if (settings) {
			for (unsigned int i = 0; i < settings->map_info_count; i++)
				((ui_hdl_hud_e *)view->handler_entity)->sub_a12e0(settings->map_info[i].get_text(), i + 1);
		}
	}
}

// The linker folded this copy with game_base_proc_t::play_theme (0xe5190).
void game_base_proc_t::sub_e5190()
{
	if (mode != 12) {
		if (!theme)
			theme = snd_new("music/e01/duke_theme.ogg", 14, (entity_proc_t *)-1);
		if (theme && !snd_playing(theme))
			snd_play(theme);
	}
}

void game_base_proc_t::play_theme()
{
	if (mode != 12) {
		if (!theme)
			theme = snd_new("music/e01/duke_theme.ogg", 14, (entity_proc_t *)-1);
		if (theme && !snd_playing(theme))
			snd_play(theme);
	}
}

void game_base_proc_t::stop_theme()
{
	if (theme)
		snd_delete(theme);
	theme = 0;
}

void game_base_proc_t::ask(const char *text, const char *yes, const char *no, const char *yes_command, const char *no_command, const char *key, int next)
{
	message_text.set(text);
	message_yes.set(yes);
	message_no.set(no);
	message_yes_command.set(yes_command);
	message_no_command.set(no_command);
	message_key.set(key);
	sub_e4a20(true);
	sub_e0ae0(9);
	set_mode_after(next);
}

void game_base_proc_t::sub_e52a0(const char *text, float time, bool pause)
{
	help_message.set(text);
	help_time = time;
	help_pause = pause;
}

void game_base_proc_t::sub_e52d0()
{
	help_time = 0;
	help_fade = 0;
	vf_7();
}

bool write_bmp(void *file, const hbmp_t *bitmap);	// bitmap_file.cpp
int control_flags(ui_event_t *event);	// 0xe60b0
void picture_taken(const hbmp_t *picture);	// 0xe5e40

void game_base_proc_t::vf_7()
{
	rect_t r;
	float top = 0;
	ui_window_e *window = ui_wget("system_game2", "area_help", 0);
	if (help_fade > 0.0f && mode == 7 && world)
		ui_wshow(window, 0);
	else
		ui_whide(window);
	if (world && window) {
		if (help_time > 0.0f)
			help_time = V_MAX(0, help_time - (float)get_server_tdelta(world));
		if (help_time != 0.0f)
			help_fade = V_MIN(1, help_fade + (float)get_server_tdelta(world) * 5.0f);
		else
			help_fade = V_MAX(0, help_fade - (float)get_server_tdelta(world) * 5.0f);
		if (help_fade > 0.0f) {
			char *pml = (char *)mem_sys_alloc(strlen(help_message.get_text()) + 1024);
			int c = help_fade * 255.0f;
			char key[256];
			if (help_pause)
				sprintf(key, "<br><COLOR VALUE=%08X>@@i_press_key@@", (c << 24) | 0xffcc99);
			else
				key[0] = 0;
			ui_text_e *text = (ui_text_e *)window->vf_74(1);
			if (text) {
				sprintf(pml, "<FONT FACE=help.font><ALIGN VSTYLE=CENTER><COLOR VALUE=%08X><CENTER>%s%s</CENTER></ALIGN>", (c << 24) | 0xffffff, help_message.get_text(), key);
				r = text->coords;
				r.t = 0;
				r.b = text->csystem.b;
				pml_set_ref(text->csystem.r, text->csystem.b);
				text->to_screen(&r);
				pml_set_bounds(&r);
				pml_get_bounds(pml, &r);
				text->to_csystem(&r);
				top = text->coords.b - (r.b - r.t) - 30.0f;
				text->text.set(pml);
				text->coords.t = top;
				text->vf_83(1);
			}
			ui_frame_e *frame = (ui_frame_e *)window->vf_74(2);
			if (frame) {
				frame->color = (((((c << 8) | c) << 8) | c) << 8) | c;
				frame->coords.t = top;
				frame->vf_83(1);
			}
			mem_sys_free(pml);
		}
	}
}

void game_base_proc_t::sub_e55d0(object_e *view)
{
	snd_set_current_tag(view->server);
	snd_enable_tag(view->server, 1);
	wm_object(0, view);
}

bool game_base_proc_t::close_top()
{
	ui_window_e *dialog = ui_wget("dialog", 0, 1);
	ui_window_e *screen = ui_wget("screen", 0, 1);
	if (dialog) {
		cmd_execute("ui h :dialog");
		return true;
	}
	if (screen) {
		if (!strcmp(screen->name, "menu_episode")) {
			game_module->field_84 = true;
			cmd_execute("ui s menu_loadgame:screen:ui_hdl_loadgame ui/scripts/scr_loadgame.sc");
			return true;
		}
		if (!strcmp(screen->name, "intro")) {
			cmd_execute("ui h :screen");
			return false;
		}
		if (!strcmp(screen->name, "menu_main"))
			return false;
	}
	menu_command.set(main_menu_command);
	show_menu(true);
	return true;
}

void game_base_proc_t::start_game(int mode, int a2, bool screen, bool wait, const char *name, int difficulty, int episode, int part, bool restart, bool quick)
{
	map_request_t *request = new map_request_t;
	request->difficulty = difficulty;
	request->episode = episode;
	request->unk_c = 0;
	request->step = 0;
	request->part = part;
	request->name.set(name);
	request->kind = mode;
	request->screen = screen;
	request->wait = wait;
	request->restart = restart;
	request->quick = quick;
	requests.append(request);
	restart_game = false;
	memset(kept_maps, 0, sizeof(kept_maps));
	if (world && !field_568) {
		sub_e0ae0(8);
		set_mode_after(11);
	}
}

void game_base_proc_t::vf_9()
{
	int new_mode = 7;
	vptrlist_t::node_t *node = requests.get_first();
	while (node) {
		vptrlist_t::node_t *current = node;
		map_request_t *request = (map_request_t *)node->ptr;
		node = node->next;
		switch (request->step) {
		case 0:
			cmd_execute("ui h :securitycam");
			if (mode == 8)
				break;
			request->step++;
			if (request->screen) {
				hide_panel();
				cmd_execute("ui h :screen");
				cmd_execute("ui h :back");
				game_module->sub_e7170(1.0f, true, true);
			}
			break;
		case 1:
			cvar_get("g_dval6")->set("0");
			request->step++;
			break;
		case 2:
			request->step = 3;
			switch (request->kind) {
			case 0:
				vf_10(0);
				if (request->difficulty > -1)
					game_module->state->difficulty = request->difficulty;
				game_module->state->remove_maps(0);
				game_module->state->reset(game_module->state->difficulty);
				game_module->state->field_2a774 = -1;
				spawn_map(request->unk_c, request->name.get_text());
				break;
			case 1:
				load_game(request->unk_c, request->name.get_text(), request->episode, request->part, request->difficulty, request->restart, request->quick);
				break;
			case 2:
				play(request->unk_c, request->name.get_text());
				new_mode = 6;
				if (!field_568)
					unk_570.set("");
				break;
			case 3:
				new_episode(request->unk_c, request->difficulty);
				break;
			}
			if (!world) {
				show_menu(false);
				game_module->sub_e7170(0, false, false);
			}
			sub_e4a20(true);
			if (request->wait)
				unk_558 = true;
			else
				unk_558 = false;
			game_module->sub_e7d70();
			field_5b4 = 0;
			break;
		}
		if (request->step > 2) {
			if (world && mode == 11)
				sub_e0ae0(new_mode);
			delete request;
			requests.remove_pos(current);
		}
	}
}

void command_quit()
{
	if (game_module && game_module->game)
		game_module->game->quit();
}

void command_map()
{
	if (game_module && game_module->game)
		game_module->game->cmd_map();
}

void command_load()
{
	if (game_module && game_module->game)
		game_module->game->cmd_load();
}

void command_new()
{
	if (game_module && game_module->game)
		game_module->game->cmd_new();
}

void command_record()
{
	if (game_module && game_module->game)
		game_module->game->cmd_record();
}

void command_play()
{
	if (game_module && game_module->game)
		game_module->game->cmd_play();
}

void command_exit()
{
	if (game_module && game_module->game)
		game_module->game->cmd_exit();
}

void command_pause()
{
	if (game_module && game_module->game)
		game_module->game->cmd_pause();
}

void command_give()
{
	if (game_module && game_module->game)
		game_module->game->cmd_give();
}

void command_camera()
{
	if (game_module && game_module->game)
		game_module->game->cmd_camera();
}

void command_credits()
{
	if (game_module && game_module->game)
		game_module->game->cmd_credits();
}

void command_nuke_crash()
{
	if (game_module && game_module->game)
		game_module->game->cmd_nuke_crash();
}

void command_skip()
{
	if (game_module && game_module->game)
		game_module->game->cmd_skip();
}

void command_weap()
{
	entity_t *player = wm_get_input ? wm_get_input(0) : 0;
	int weapon = 0;
	if (player && (player->type & 2) && (player->type_user & 0x100)) {
		if (cmd_argc() >= 2)
			weapon = v_atoi(cmd_argv()[1]);
		((actor_player_e *)player)->vf_144(weapon);
	}
}

void command_kill()
{
	if (wm_get_input) {
		entity_t *player = wm_get_input(0);
		if (player && (player->type & 2) && (player->type_user & 0x100))
			((actor_player_e *)player)->sub_7a2d0(true);
	}
}

void command_escape()
{
	if (game_module && game_module->game)
		game_module->game->cmd_escape();
}

void command_help()
{
	if (game_module && game_module->game)
		game_module->game->cmd_help();
}

void command_save()
{
	if (game_module && game_module->game)
		game_module->game->cmd_save(true);
}

void command_quicksave()
{
	if (game_module && game_module->game)
		game_module->game->cmd_save(false);
}

void command_quickload()
{
	if (game_module && game_module->game)
		game_module->game->cmd_quickload();
}

void command_restart()
{
	if (game_module && game_module->game)
		game_module->game->cmd_restart();
}

void command_screenshot()
{
	if (game_module && game_module->game)
		game_module->game->cmd_screenshot();
}

void command_letterbox()
{
	if (game_module && game_module->game)
		game_module->game->cmd_letterbox();
}

void command_overkill()
{
	if (game_module && game_module->game)
		game_module->game->cmd_overkill();
}

void command_use()
{
	if (wm_get_input) {
		entity_t *player = wm_get_input(0);
		if (player && (player->type & 2) && (player->type_user & 0x100))
			((actor_player_e *)player)->field_ebe = true;
	}
}

void delete_game_process(vprocess_t *process)
{
	delete process;
	if (has_game_module())
		game_module->game = 0;
}

void lock_process()
{
	if (game_module->process)
		game_module->process->lock();
}

void unlock_process()
{
	if (game_module->process)
		game_module->process->unlock();
}

