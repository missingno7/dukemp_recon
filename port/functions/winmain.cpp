// unit: src/prism3d/winmain.cpp
// replaces: int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
// Port: the same steps in the same order. Left out: the crash log, the change of folder (port/platform/sdl_main.cpp), the path for DLLs, the start of WinSock.
extern void port_check();

extern "C" int port_main(int argc, char **argv)
{
	int size;
	char line[128];
	char path[1024];

	cdl_init(argc, argv);
	log_open(defaults.log_name, true);
	message_init();
	process_mm_init();
	p3shared_init(port_open_module(""));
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
	if (cdl_param("-portcheck", 1) > 0) {  // port: ends here, without a window; port/tests
		port_check();
		process_delete_all();
	} else if (hw_open())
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
	return 0;
}
