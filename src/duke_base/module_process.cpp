// The process of the module (0xe65e0..0xe6690). A file of its own: its copy of main_menu_command lies at 0x178270, behind the variables of the console. Names ours.
#include "game/menu_command.h"
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/module_process.h"
#include "p3/p3_system.h"

void unload_assets();	// register_assets.cpp

int module_signal = 0;	// 0x1869b0: last signal of the process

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
