// Main program (0x246c0-0x2521b). File name and all names but the exported functions: ours.
#include <windows.h>
#undef RGB
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include "prism3d/cmd.h"
#include "prism3d/core.h"
#include "prism3d/hw.h"
#include "prism3d/inp.h"
#include "prism3d/main.h"
#include "prism3d/msjexhnd.h"
#include "prism3d/new.h"
#include "prism3d/process.h"
#include "prism3d/rend.h"
#include "prism3d/script.h"
#include "prism3d/spawn.h"
#include "prism3d/sys.h"
#include "prism3d/ui.h"
#include "prism3d/vfs.h"
#include "p3/p3_image.h"

// 256 bytes at 0xa1d40, between two pointers of client_if.cpp (end of this file); nothing refers to them. Size proven, type and name ours.
char module_path[256];

// These stand behind the pointers of client_if.cpp in .bss, in this order:
// variables with an initial value of zero keep the order of their declaration, the others are sorted by name.
ui_mgr_t *ui_mgr = 0;
spawner_t *spawn_mgr = 0;
subsys_t *subsys = 0;
core_t *core = 0;
class snd_device_t *snd_device = 0;
bool no_sound = false;
bool edit_ui = false;

// Only the log name is used. The bytes from 0x704b8 on are proven; that all of them are members of one structure is a guess, as nothing refers to the others.
static struct {
	char data_path[256];
	char sound_device[256];
	char config_name[16];
	char log_name[128];
	char mode[128];
	char fullscreen_mode[128];
	char device[128];
	char renderer[128];
} defaults = { "data", "ds8", "prism3d.cfg", "prism3d.log", "640x480x16", "640x480x16", "default", "gl" };

static cvar_t game_var = { "GAME", "", 2, 0, false, true };
static cvar_t cd_var = { "CD", "", 2, 0, false, true };
static cvar_t icon_var = { "ICON", "", 2, 0, false, true };
static cvar_t host_var = { "HOST", "", 2, 0, false, true };
static cvar_t title_var = { "TITLE", "Prism3D Engine", 2, 0, false, true };

// Copies a path and closes it with a slash.
inline void copy_path(char *d, const char *s, unsigned int size)
{
	unsigned int n = strlen(s);

	if (n >= size)
		n = size - 1;
	memcpy(d, s, n);
	if (n <= size - 2 && d[n - 1] != '/' && s[n - 1] != '\\')
		d[n++] = '/';
	d[n] = '\0';
}

// Options that come before the first message.
void parse_options()
{
	if (cdl_param("-editui", 1) > 0)
		edit_ui = true;
	if (cdl_param("-log", 1) > 0 && cdl_argc() >= 2)
		strcpy(defaults.log_name, cdl_argv(1));
	if (cdl_param("-nosound", 1) > 0)
		no_sound = true;
	if (cdl_param("-game", 1) > 0 && cdl_argc() >= 2) {
		if (cvar_get("GAME")) {
			error("game already specified");
			return;
		}
		v_strncpy0(game_var.def_text, cdl_argv(1), sizeof(game_var.def_text));
		cvar_register_variable(&game_var, false);
	}
	if (cdl_param("-cd", 1) > 0 && cdl_argc() >= 2) {
		if (cvar_get("CD")) {
			error("cd already specified");
			return;
		}
		copy_path(cd_var.def_text, cdl_argv(1), sizeof(cd_var.def_text));
		cvar_register_variable(&cd_var, false);
	}
	if (cdl_param("-icon", 1) > 0 && cdl_argc() >= 2) {
		if (cvar_get("ICON")) {
			error("icon already specified");
			return;
		}
		v_strncpy0(icon_var.def_text, cdl_argv(1), sizeof(icon_var.def_text));
		cvar_register_variable(&icon_var, false);
	}
	if (cdl_param("-title", 1) > 0 && cdl_argc() >= 2) {
		if (cvar_get("TITLE")) {
			error("title already specified");
			return;
		}
		v_strncpy0(title_var.def_text, cdl_argv(1), sizeof(title_var.def_text));
		cvar_register_variable(&title_var, false);
	}
	if (cdl_param("-host", 1) > 0 && cdl_argc() >= 2) {
		if (cvar_get("HOST")) {
			error("host already specified");
			return;
		}
		v_strncpy0(host_var.def_text, cdl_argv(1), sizeof(host_var.def_text));
		cvar_register_variable(&host_var, false);
	}
	for (int p = cdl_param("-env", 1); p > 0; p = cdl_param("-env", p + 1)) {
		for (int i = 1; i < cdl_argc(); i++) {
			char name[64];
			const char *s = cdl_argv(i);
			char *d;

			for (d = name; d < name + sizeof(name) && *s && *s != '='; s++, d++)
				*d = *s;
			if (d != name + sizeof(name) && *s == '=') {
				*d = '\0';
				cvar_t *v = cvar_get(name);
				if (!v) {
					v = (cvar_t *)mem_sys_alloc(sizeof(cvar_t));
					v->reset();
					v_strncpy0(v->name, name, sizeof(v->name));
					cvar_register_variable(v, true);
				}
				v_strncpy0(v->value, s + 1, sizeof(v->value));
			} else
				error("invalid env: %s", cdl_argv(i));
		}
	}
}

// Options that change variables after the configuration was read.
void parse_late_options()
{
	for (int p = cdl_param("-lenv", 1); p > 0; p = cdl_param("-lenv", p + 1)) {
		for (int i = 1; i < cdl_argc(); i++) {
			char name[64];
			const char *s = cdl_argv(i);
			char *d;

			for (d = name; d < name + sizeof(name) && *s && *s != '='; s++, d++)
				*d = *s;
			if (d != name + sizeof(name) && *s == '=') {
				*d = '\0';
				cvar_t *v = cvar_get(name);
				if (!v) {
					v = (cvar_t *)mem_sys_alloc(sizeof(cvar_t));
					v->reset();
					v_strncpy0(v->name, name, sizeof(v->name));
					cvar_register_variable(v, true);
				}
				v_strncpy0(v->text, s + 1, 64);
			} else
				error("invalid env: %s", cdl_argv(i));
		}
	}
}

// The name of the game is the last line of prism3d.ini.
const char *read_ini(char *game)
{
	text_parser_t parser;
	int size;
	char line[128];

	void *text = v_readfile("prism3d.ini", &size);
	if (!text)
		strcpy(game, "");
	else {
		parser.set_buffer(text, size);
		while (!parser.finished_reading()) {
			if (parser.read_line(line, sizeof(line)))
				strcpy(game, line);
		}
		v_freefile(text);
	}
	return game;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	int size;
	char line[128];
	char path[1024];
	WSADATA data;
	char start_dir[2048];

	GetCurrentDirectory(1024, start_dir);
	g_MSJExceptionHandler.SetLogFileName("prism3d.crash");
	cdl_init(__argc, __argv);
	v_strncpy(path, cdl_argv(0), 1024);
	char *p = strrchr(path, '\\');
	if (p)
		*p = '\0';
	SetCurrentDirectory(path);
	log_open(defaults.log_name, true);
	message_init();
	process_mm_init();
	p3shared_init(GetModuleHandle(0));
	_fmode = _O_BINARY;
	parse_options();
	if (!cvar_get("GAME")) {
		if (read_ini(game_var.def_text) == "") {
			error("cannot find prism3d.ini");
			_exit(-1);
		}
		cvar_register_variable(&game_var, false);
	}
	core_check_system();
	core_register_window_class();
	message("<cor> starting %s...", game_var.def_text);
	vfs_init();
	cmd_init();
	inp_init_impulses();
	inp_init();
	rend_init();
	net_init();
	core_register_commands();

	v_snprintf(path, sizeof(path), "%s/init.cfg", game_var.def_text);
	char *text = (char *)v_readfile(path, &size);
	if (!text) {
		error("failed to read ini-file");
		return 1;
	}
	cmd_execute_block(text, size);
	v_freefile(text);
	parse_late_options();
	v_snprintf(path, sizeof(path), "PATH=sys;%s/sys;%s", game_var.def_text, getenv("PATH"));
	putenv(path);
	memset(&data, 0, sizeof(data));
	WSAStartup(0x101, &data);

	core = new core_t(0);
	process_add(core, (unsigned int)-1, 0, 0);
	sys_init(core);
	verbose("<cor> detecting system capabilities");
	rgb_init();
	snd_init();
	build_fast_sqrt();
	pml_init();
	rend_cache_init();
	rend_clear_stack();
	rend_reset_camera();
	process_set_game(game_var.def_text);
	process_init();
	subsys = new subsys_t;
	process_add(subsys, 0, 0, 0);
	process_add(subsys, (unsigned int)-2, 1, 0);
	script_init();
	spawn_mgr = new spawner_t;
	process_add(spawn_mgr, 1, 0, 0);
	script_link_dlls("sys", true);
	ui_mgr = new ui_mgr_t;
	process_add(ui_mgr, (unsigned int)-3, 0, 0);
	v_snprintf(path, sizeof(path), "%s/sys", game_var.def_text);
	script_link_dlls(path, !edit_ui);
	if (edit_ui) {
		sys_library("sys/uiedit", true);
		cvar_get("i_grabpointer")->set("0");
	}
	dlguard_proc_t *client = (dlguard_proc_t *)sys_library("sys/client", true);
	if (client)
		client_if_init(client->dll_handle);
	verbose("<cor> prismtools init");
	con_init();
	if (cdl_param("-map", 1)) {
		if (cdl_argc() == 2) {
			v_snprintf(line, sizeof(line), "map %s", cdl_argv(1));
			cmd_add(line);
		} else if (cdl_argc() == 3) {
			v_snprintf(line, sizeof(line), "map %s %s", cdl_argv(1), cdl_argv(2));
			cmd_add(line);
		}
	}
	if (hw_open())
		verbose("<cor> running processes");
	else {
		error("*****************************************");
		error("can't initialize gfx subsystem... exiting");
		error("*****************************************");
		process_delete_all();
	}
	process_run();
	hw_stop_input();
	hw_close();
	script_delete_db();
	net_shutdown();
	sys_shutdown();
	pml_shutdown();
	rend_cache_shutdown();
	rend_shutdown();
	rend_empty();
	vfs_unmount_all();
	vfs_shutdown();
	core_window_shutdown();
	message_shutdown();
	p3shared_shutdown();
	rend_empty();
	cvar_free_shadows();
	log_close();
	SetCurrentDirectory(start_dir);
	WSACleanup();
	return 0;
}

// The interface of client.dll is part of this file: its pointers share the .bss of this file (0xa1d30-0xa1e5d), client_if_init stands
// behind WinMain. client.cpp does the same with its interface files.
#undef P3_IF_UNPROVEN
#define P3_IF_UNPROVEN(name) extern "C" void (__cdecl *name)(void)
#include "vexgen/client_if.cpp"
