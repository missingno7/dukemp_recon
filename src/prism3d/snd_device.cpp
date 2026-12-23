// Selection of the sound device (0x21d90-0x2209f). A source file of its own: its variables (0x6f9d8) stand behind a string of snd.cpp (0x6f9cc).
// File name: ours.
#include <string.h>
#include "prism3d/snd.h"
#include "prism3d/hw.h"
#include "prism3d/cmd.h"
#include "prism3d/process.h"
#include "prism3d/main.h"
#include "prism3d/snd_proc.h"
#include "prism3d/new.h"

P3_EXPORT void snd_restart();
P3_EXPORT void snd_device_info();

cvar_t s_device = { "s_device", "ds8", 2, 0, true };
static cmd_t restart_cmd = { "s_restart", snd_restart };
static cmd_t info_cmd = { "s_info", snd_device_info };

void snd_init()
{
	snd_sys_init();
	cvar_register_variable(&s_device, 0);
	cmd_register_command(&restart_cmd);
	cmd_register_command(&info_cmd);
	process_add(new snd_proc_t, -1, 0, 0);
}

bool snd_device_select(snd_device_t *d)
{
	if (snd_device) {
		snd_device->shutdown();
		snd_device->state = HS_shutdown;
		snd_device = 0;
	}
	if (d) {
		message("<snd_man> select device (%s)", d->ref_name);
		snd_device = d;
		if (d->init())
			return true;
		snd_device = 0;
	}
	message("<snd_man> select device = NULL");
	return false;
}

P3_EXPORT snd_device_t *snd_device_get(int n)
{
	int count = hw_device_count();
	int k = 0;

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->type == HT_sound && n == k++)
			return (snd_device_t *)d;
	}
	message("<snd_man> get device = NULL");
	return 0;
}

void snd_device_shutdown()
{
	if (snd_device) {
		snd_device->shutdown();
		snd_device = 0;
	}
}

P3_EXPORT int snd_device_count()
{
	int count = hw_device_count();
	int k = 0;

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		if (d->type == HT_sound)
			k++;
	}
	message("<snd_man> device count : %d", k);
	return k;
}

snd_device_t *snd_eval_devicestring(const char *s)
{
	int count = hw_device_count();

	message("<snd_man> hw_device_count = %d, searching = %s", count, s);
	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);
		message("<snd_man> eval device %d, %s", i, d->ref_name);
		if (d->detected && d->type == HT_sound) {
			message("<snd_man> eval device (detected & HT_sound)");
			if (!_stricmp(d->ref_name, s))
				return (snd_device_t *)d;
			message("<snd_man> eval device (compare failed)");
		}
	}
	message("<snd_man> eval device = NULL");
	return 0;
}

bool snd_device_init()
{
	snd_device_select(snd_eval_devicestring(s_device.get_string()));
	return true;
}

P3_EXPORT void snd_restart()
{
	if (snd_device) {
		if (!_stricmp(snd_device->ref_name, s_device.get_string())) {
			if (!snd_device->restart())
				snd_device = 0;
			return;
		}
		snd_device_shutdown();
	}
	snd_device_init();
}

P3_EXPORT void snd_apply()
{
	snd_sys_apply();
}

P3_EXPORT void snd_device_info()
{
	if (snd_device)
		snd_device->snd_dev_info();
}
