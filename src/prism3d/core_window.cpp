// Main window and render window (0x26e70-0x26f24). File name: ours.
#include <windows.h>
#undef RGB
#include "prism3d/rend.h"
#include "p3/p3_math.h"

P3_EXPORT HWND core_create_context_window();

extern HWND main_window;
extern HWND gwindow;

static rect_t client_rect;

P3_EXPORT void core_destroy_context_gwindow(HWND window)
{
	rend_pump_messages();
	DestroyWindow(window);
	ShowWindow(main_window, SW_MINIMIZE);
	gwindow = 0;
	rend_pump_messages();
}

bool core_create_main_window()
{
	main_window = core_create_context_window();
	if (!main_window) {
		error("<sys> create_window: failed");
		return false;
	}
	message("<sys> create_window: OK ...");
	return true;
}

void core_update_main_window()
{
	UpdateWindow(main_window);
}

void wm_set_client_rect(int x, int y, int width, int height)
{
	client_rect.l = (float)x;
	client_rect.r = (float)(x + width);
	client_rect.b = (float)(y + height);
	client_rect.t = (float)y;
}
