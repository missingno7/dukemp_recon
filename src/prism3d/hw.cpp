// Hardware device list. File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <winsock.h>
#undef RGB
#include "prism3d/cmd.h"
#include "prism3d/hw.h"
#include "prism3d/inp.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "prism3d/sys.h"
#include "prism3d/window.h"

P3_EXPORT void core_destroy_context_gwindow(HWND__ *window);
bool snd_device_init();
bool rend_open();
void rend_get_system();

static hw_context_t context;
static hw_device_t *device_table[32];
static int device_count;

// The alignment padding in hw_set_new_context shows a do-while(0) macro.
#define SET_WINDOW(w) do { context.window = (w); } while (0)

void hw_set_context(hw_context_t *c)
{
	context = *c;
}

void hw_set_new_context(hw_context_t *c)
{
	hw_suspend_all();
	if (context.window != c->window) {
		if (!c->window)
			core_destroy_context_gwindow(gwindow);
		SET_WINDOW(c->window);
	}
	if (context.window)
		rend_update_window();
	hw_revive_all();
}

hw_context_t *hw_get_context()
{
	return &context;
}

void hw_device_insert(hw_device_t *d)
{
	d->detected = d->detect();
	if (!d->detected)
		warning("<cor> device %s not detected...", d->ref_name);
	device_table[device_count++] = d;
}

void hw_device_remove(hw_device_t *d)
{
	for (int i = 0; i < device_count; i++)
		if (device_table[i] == d) {
			device_table[i] = device_table[--device_count];
			return;
		}
}

int hw_device_count()
{
	return device_count;
}

hw_device_t *hw_device_get(int i)
{
	return device_table[i];
}

bool hw_init(hw_device_t *d)
{
	return d->init();
}

void hw_shutdown(hw_device_t *d)
{
	d->shutdown();
}

void hw_suspend(hw_device_t *d)
{
	d->suspend();
	d->state = HS_suspended;
}

void hw_revive(hw_device_t *d)
{
	d->revive();
	d->state = HS_running;
}

void hw_frame()
{
	for (int i = 0; i < device_count; i++)
		if (device_table[i]->state == HS_running)
			device_table[i]->handler();
}

#define VERSION "1.0.1"

inline const char *cvar_string(const char *name)
{
	return cvar_get(name)->get_string();
}

// Starts video and sound and reports what was found.
bool hw_start_devices()
{
	message("<cor> engine version : \\c%s %s \\g(release)", VERSION " (Jun 11 2002)", sys_get_system_string());
	if (!rend_open())
		return false;
	message("<rnd> gfx driver: \\c%s\\d", cvar_string("r_device"));
	message("<rnd> gfx renderer: \\c%s\\d", cvar_string("r_renderer"));
	message("<rnd> low driver: \\c%s\\d", cvar_string("r_hw"));
	message("<rnd> vendor: \\c%s\\d", cvar_string("r_vendor"));
	message("<rnd> version: \\c%s\\d", cvar_string("r_version"));
	message("<rnd> resolution: \\c%s\\d", cvar_string("r_mode"));
	if (!no_sound) {
		snd_device_init();
		message("<snd> snd driver: \\c%s\\d", cvar_string("s_device"));
	}
	return true;
}

void hw_stop_input()
{
	inp_shutdown();
}

void hw_suspend_all()
{
	for (int i = 0; i < device_count; i++)
		if (device_table[i]->state == HS_running)
			hw_suspend(device_table[i]);
}

void hw_revive_all()
{
	for (int i = 0; i < device_count; i++)
		if (device_table[i]->state == HS_suspended)
			hw_revive(device_table[i]);
}

// Creates the window and starts all devices. False: no video.
bool hw_open()
{
	hw_context_t c;
	WSADATA data;

	core_create_main_window();
	core_update_main_window();
	c.main = main_hwnd;
	c.window = 0;
	hw_set_context(&c);
	rend_empty();
	rend_get_system();
	if (!hw_start_devices())
		return false;
	inp_open();
	memset(&data, 0, sizeof(data));
	WSAStartup(0x101, &data);
	return true;
}

void hw_close()
{
	for (int i = 0; i < device_count; i++)
		if (device_table[i]->state != HS_shutdown)
			device_table[i]->shutdown();
	WSACleanup();
}
