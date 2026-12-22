// Hardware device list. File name: ours.
#include "prism3d/hw.h"
#include "prism3d/rend.h"

P3_EXPORT void core_destroy_context_gwindow(HWND__ *window);
extern HWND__ *gwindow;

static hw_context_t context;
static hw_device_t *devices[32];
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
	devices[device_count++] = d;
}

void hw_device_remove(hw_device_t *d)
{
	for (int i = 0; i < device_count; i++)
		if (devices[i] == d) {
			devices[i] = devices[--device_count];
			return;
		}
}

int hw_device_count()
{
	return device_count;
}

hw_device_t *hw_device_get(int i)
{
	return devices[i];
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

// The functions between hw_revive and these two (0x1bec0-0x1c10f) are missing.
void hw_suspend_all()
{
	for (int i = 0; i < device_count; i++)
		if (devices[i]->state == HS_running)
			hw_suspend(devices[i]);
}

void hw_revive_all()
{
	for (int i = 0; i < device_count; i++)
		if (devices[i]->state == HS_suspended)
			hw_revive(devices[i]);
}
