// unit: src/prism3d/sys.cpp
// replaces: void sys_init(dlguard_proc_t *host)
// Port: the system is asked through port.h. Windows XP and Linux are the nearest of the kinds that the engine knows; nothing depends on it.
void sys_init(dlguard_proc_t *host)
{
	message("<sys> init");
	tmr_init();
	vtmr_init();
	sys_timer = vtmr_new();
	cvar_register_variable(&sys_info, false);
	vars = (sys_var_t **)mem_sys_alloc(VAR_BLOCK * sizeof(sys_var_t *));
	vars[0] = 0;
	rnd.seed((unsigned int)tmr_read());
	if (host) {
		host->dll_handle = port_open_module("");
		loaded_dlls[num_dlls].proc = host;
		loaded_dlls[num_dlls].name[0] = '\0';
		num_dlls++;
	}
#ifdef _WIN32
	os_id = OS_WINXP;
	os_ver_major = 5;
	osminor = 1;
#else
	os_id = OS_LINUX;
#endif
	v_snprintf0(sys_info.def_text, sizeof(sys_info.def_text), "%s (port)", port_platform());
	message("<sys> running on %s", sys_info.def_text);
}
// unit: src/prism3d/sys.cpp
// replaces: vprocess_t *sys_library(const char *name, bool client)
// Port: the module is a part of the program. The error text of Windows is replaced.
vprocess_t *sys_library(const char *name, bool client)
{
	int i;

	if (!name)
		return loaded_dlls[0].proc;
	for (i = 1; i < num_dlls; i++)
		if (loaded_dlls[i].proc && !strcmp(loaded_dlls[i].name, name))
			return loaded_dlls[i].proc;

	message("<sys> linking %s", name);
	HINSTANCE__ *dll = port_open_module(name);
	if (!dll) {
		error("<%s> can't load library: %s", name, "not a part of the port");
		return 0;
	}
	dll_register_t reg = (dll_register_t)GetProcAddress(dll, "DLL_register");
	if (!reg) {
		error("<%s> can't get DLL_register ptr", name);
		return 0;
	}
	vprocess_t *proc = reg(loaded_dlls[0].proc, dll);
	if (!proc) {
		error("<%s> failed to register", name);
		return 0;
	}
	loaded_dlls[num_dlls].proc = proc;
	strcpy(loaded_dlls[num_dlls].name, name);
	num_dlls++;
	loaded_dlls[0].proc->lock();

	sys_app_info = (dll_app_info_t)GetProcAddress(dll, "DLL_app_info");
	if (sys_app_info) {
		app_info_t info;

		memset(&info, 0, sizeof(info));
		info.window = hw_get_context()->window;
		info.window_proc = 0;
		info.instance = port_open_module("");
		info.host = cvar_get("HOST") != 0;
		sys_app_info(&info);
	}
	lib_init = (dll_func_t)GetProcAddress(dll, "DLL_game_init");
	if (client && lib_init)
		lib_init();
	return proc;
}
// unit: src/prism3d/sys.cpp
// replaces: void tmr_init()
void tmr_init()
{
}
// unit: src/prism3d/sys.cpp
// replaces: void tmr_shutdown()
void tmr_shutdown()
{
}
// unit: src/prism3d/sys.cpp
// replaces: unsigned __int64 tmr_read()
unsigned __int64 tmr_read()
{
	return port_us();
}
// unit: src/prism3d/sys.cpp
// replaces: void sys_frame()
// Port: the clock of the frames is smoothed (port_frame_us).
void sys_frame()
{
	vtmr_update(port_frame_us());
	if (sys_timer) {
		frame_time = sys_timer->delta / 1000000.0;
		sys_time += frame_time;
	} else
		error("<sys> sys not inited!");
}
// unit: src/prism3d/sys.cpp
// replaces: unsigned __int64 tmr_get_cycles()
// Port: a counter of the system in place of the counter of the processor; get_cpu_speed says how fast it runs.
unsigned __int64 tmr_get_cycles()
{
	return port_counter();
}
