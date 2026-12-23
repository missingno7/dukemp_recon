// System services: libraries, clock, named variables of the program (0x21d0-0x2ccf). Function names: export table; file, type,
// member and other names: ours.
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <errno.h>
#include "prism3d/prism3d.h"
#include "prism3d/sys.h"
#include "prism3d/cmd.h"
#include "prism3d/hw.h"
#include "p3/p3_math.h"
#include "p3/p3_process.h"
#include "p3/p3_system.h"

enum os_type_t {
	OS_UNKNOWN,
	OS_LINUX,
	OS_WIN95,
	OS_WIN98,
	OS_WINME,
	OS_WINNT,
	OS_WIN2000,
	OS_WINXP,
	OS_MAC,
	OS_OS2
};

// Libraries of the game. The first entry is the program itself.
struct library_t {  // size 0x44
	char name[64];
	vprocess_t *proc;  // 0x40
	library_t() { proc = 0; }
};

// What DLL_app_info gets.
struct app_info_t {
	HWND__ *window;
	WNDPROC window_proc;
	HINSTANCE__ *instance;
	bool host;
};

typedef vprocess_t *(*dll_register_t)(vprocess_t *host, HINSTANCE__ *dll);
typedef void (*dll_app_info_t)(app_info_t *);
typedef void (*dll_func_t)();

static cvar_t sys_info = { "sys_info", "<unknown>", 2, 0, false, true };

static int os_type;
static vtimer_t *timer;
static int os_major;
static randomizer_t rnd;
static int os_minor;
static library_t libs[32];
static double last_delta;
static double sys_time;
static dll_func_t game_init;
static dll_app_info_t app_info;
sys_var_t **sys_vars;  // null-terminated
static int num_libs;

const char *os_name(int os);
void tmr_init();
void tmr_shutdown();

void sys_init(dlguard_proc_t *host)
{
	OSVERSIONINFO v;

	message("<sys> init");
	tmr_init();
	vtmr_init();
	timer = vtmr_new();
	cvar_register_variable(&sys_info, false);
	sys_vars = (sys_var_t **)mem_sys_alloc(VAR_BLOCK * sizeof(sys_var_t *));
	sys_vars[0] = 0;
	rnd.seed((unsigned int)tmr_read());
	if (host) {
		host->dll_handle = GetModuleHandle(0);
		libs[num_libs].proc = host;
		libs[num_libs].name[0] = '\0';
		num_libs++;
	}
	v.dwOSVersionInfoSize = sizeof(v);
	if (GetVersionEx(&v)) {
		os_minor = v.dwMinorVersion;
		os_major = v.dwMajorVersion;
		if (v.dwPlatformId == VER_PLATFORM_WIN32_NT) {
			switch (os_major) {
			case 4:
				os_type = os_minor == 0 ? OS_WINNT : OS_UNKNOWN;
				break;
			case 5:
				switch (os_minor) {
				case 0:
					os_type = OS_WIN2000;
					break;
				case 1:
					os_type = OS_WINXP;
					break;
				default:
					os_type = OS_UNKNOWN;
				}
			}
		} else {
			switch (os_major) {
			case 4:
				switch (os_minor) {
				case 0:
					os_type = OS_WIN95;
					break;
				case 10:
					os_type = OS_WIN98;
					break;
				case 90:
					os_type = OS_WINME;
					break;
				default:
					os_type = OS_UNKNOWN;
				}
				break;
			default:
				os_type = OS_UNKNOWN;
			}
		}
		v_snprintf0(sys_info.def_text, sizeof(sys_info.def_text), "%s version %d.%d", os_name(os_type), os_major, os_minor);
		message("<sys> running on %s", sys_info.def_text);
	} else
		error("<sys> can't get system version");
}

const char *os_name(int os)
{
	switch (os) {
	case OS_LINUX: return "Linux";
	case OS_WIN95: return "Win95";
	case OS_WIN98: return "Win98";
	case OS_WINME: return "WinMe";
	case OS_WINNT: return "WinNT";
	case OS_WIN2000: return "Win2000";
	case OS_WINXP: return "WinXP";
	case OS_MAC: return "Mac";
	case OS_OS2: return "OS2";
	}
	return "Unknown";
}

const char *sys_get_system_string()
{
	return sys_info.value;
}

void sys_shutdown()
{
	message("<sys> shutting down");
	while (sys_vars[0])
		sys_unregister_var(sys_vars[0]->name);
	mem_sys_free(sys_vars);
	vtmr_delete(timer);
	timer = 0;
	vtmr_shutdown();
	tmr_shutdown();
}

void sys_frame()
{
	vtmr_update(tmr_read());
	if (timer) {
		last_delta = timer->delta / 1000000.0;
		sys_time += last_delta;
	} else
		error("<sys> sys not inited!");
}

unsigned int sys_get_random_seed()
{
	return (unsigned int)tmr_read();
}

double sys_get_lastdelta()
{
	return last_delta;
}

void sys_set_time(double t)
{
	sys_time = t;
}

double sys_get_time()
{
	return sys_time;
}

double sys_get_timedelta(double *last)
{
	double d = sys_time - *last;

	*last = sys_time;
	return d;
}

float sys_rand()
{
	return rnd.rand();
}

LRESULT CALLBACK window_proc(HWND, UINT, WPARAM, LPARAM);

vprocess_t *sys_library(const char *name, bool client)
{
	char file[256];
	char text[256];
	int i;

	if (!name)
		return libs[0].proc;
	for (i = 1; i < num_libs; i++)
		if (libs[i].proc && !strcmp(libs[i].name, name))
			return libs[i].proc;

	message("<sys> linking %s", name);
	v_snprintf(file, sizeof(file), "%s.dll", name);
	file[sizeof(file) - 1] = '\0';
	HINSTANCE__ *dll = LoadLibrary(file);
	if (!dll) {
		FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0, text, sizeof(text), 0);
		error("<%s> can't load library: %s", name, text);
		return 0;
	}
	dll_register_t reg = (dll_register_t)GetProcAddress(dll, "DLL_register");
	if (!reg) {
		error("<%s> can't get DLL_register ptr", name);
		FreeLibrary(dll);
		return 0;
	}
	vprocess_t *proc = reg(libs[0].proc, dll);
	if (!proc) {
		error("<%s> failed to register", name);
		FreeLibrary(dll);
		return 0;
	}
	libs[num_libs].proc = proc;
	strcpy(libs[num_libs].name, name);
	num_libs++;
	libs[0].proc->lock();

	app_info = (dll_app_info_t)GetProcAddress(dll, "DLL_app_info");
	if (app_info) {
		app_info_t info;

		memset(&info, 0, sizeof(info));
		info.window = hw_get_context()->window;
		info.window_proc = window_proc;
		info.instance = GetModuleHandle(0);
		info.host = cvar_get("HOST") != 0;
		app_info(&info);
	}
	game_init = (dll_func_t)GetProcAddress(dll, "DLL_game_init");
	if (client && game_init)
		game_init();
	return proc;
}

int sys_unload_library(vprocess_t *proc)
{
	for (int i = 0; i < num_libs; i++)
		if (libs[i].proc == proc) {
			if (i > 0) {
				libs[0].proc->unlock();
				dll_func_t shutdown = (dll_func_t)GetProcAddress((HINSTANCE__ *)((dlguard_proc_t *)libs[i].proc)->dll_handle, "DLL_shutdown");
				if (shutdown)
					shutdown();
				message("unloading library %s", libs[i].name);
			}
			libs[i].proc = 0;
			return i;
		}
	errno = ENOENT;
	return -1;
}

void sys_register_var_ptr(const char *name, void *ptr)
{
	unsigned char hash = var_hash(name);
	int n;

	for (n = 0; sys_vars[n]; n++)
		;
	n++;
	if (n % VAR_BLOCK == 0)
		sys_vars = (sys_var_t **)mem_sys_realloc(sys_vars, (n + VAR_BLOCK) * sizeof(sys_var_t *));
	sys_vars[n] = 0;
	n--;
	sys_vars[n] = (sys_var_t *)mem_sys_alloc(sizeof(sys_var_t) + strlen(name) + 1);
	sys_vars[n]->ptr = ptr;
	sys_vars[n]->size = -1;
	sys_vars[n]->hash = hash;
	v_stpcpy(sys_vars[n]->name, name);
}

void sys_register_var_data(const char *name, const void *data, int size)
{
	unsigned char hash = var_hash(name);
	int n;

	for (n = 0; sys_vars[n]; n++)
		;
	n++;
	if (n % VAR_BLOCK == 0)
		sys_vars = (sys_var_t **)mem_sys_realloc(sys_vars, (n + VAR_BLOCK) * sizeof(sys_var_t *));
	sys_vars[n] = 0;
	n--;
	sys_vars[n] = (sys_var_t *)mem_sys_alloc(VAR_ALIGN(sizeof(sys_var_t) + strlen(name) + 1) + size);
	sys_vars[n]->ptr = (char *)sys_vars[n] + VAR_ALIGN(sizeof(sys_var_t) + strlen(name) + 1);
	sys_vars[n]->size = size;
	sys_vars[n]->hash = hash;
	v_stpcpy(sys_vars[n]->name, name);
	memcpy(sys_vars[n]->ptr, data, size);
}

void sys_unregister_var(const char *name)
{
	unsigned char hash = var_hash(name);
	int i;

	for (i = 0; sys_vars[i]; i++)
		if (sys_vars[i]->hash == hash && !strcmp(sys_vars[i]->name, name)) {
			mem_sys_free(sys_vars[i]);
			sys_vars[i] = sys_vars[i + 1];
			while (sys_vars[i]) {
				i++;
				sys_vars[i] = sys_vars[i + 1];
			}
			break;
		}
}

void *sys_get_var(const char *name, void *def, int *size)
{
	unsigned char hash = var_hash(name);
	int i;

	for (i = 0; sys_vars[i]; i++)
		if (sys_vars[i]->hash == hash && !strcmp(sys_vars[i]->name, name)) {
			if (size)
				*size = sys_vars[i]->size;
			return sys_vars[i]->ptr;
		}
	if (size)
		*size = -2;
	return def;
}

void sys_version(int *system, int *minor, int *major)
{
	if (system)
		*system = os_type;
	if (minor)
		*minor = os_minor;
	if (major)
		*major = os_major;
}

void tmr_init()
{
	timeBeginPeriod(1);
}

void tmr_shutdown()
{
	timeEndPeriod(1);
}

unsigned __int64 tmr_read()
{
	return (unsigned __int64)timeGetTime() * 1000;
}

unsigned __int64 tmr_get_cycles()
{
	unsigned int lo, hi;

	__asm {
		rdtsc
		mov hi, edx
		mov lo, eax
	}
	return ((unsigned __int64)hi << 32) | lo;
}

unsigned __int64 tmr_cycles_to_usec(unsigned __int64 cycles)
{
	return cycles / p3d_get_cpu_speed();
}

// Empty in this version. Exported name; the linker folded it with other empty functions (0x1260), so that it belongs to this file is a guess from the prefix.
P3_EXPORT void sys_unload_libs()
{
}
