// Main window and render window (0x26c10-0x26f54). File name: ours.
#include <windows.h>
#undef RGB
#include <stdlib.h>
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "p3/p3_math.h"

HWND main_window;
HWND gwindow;
rect_t client_rect;

P3_EXPORT HWND core_create_context_window()
{
	char title[256];

	cvar_t *v = cvar_get("TITLE");
	if (v)
		v_strncpy(title, v->get_string(), 200);
	else
		strcpy(title, "Prism3D Engine");
	v = cvar_get("HOST");
	if (v && v->get_string()) {
		HWND window = (HWND)strtol(v->get_string(), 0, 16);
		POINT p;
		RECT r;
		p.x = p.y = 0;
		GetClientRect(window, &r);
		ClientToScreen(window, &p);
		client_rect.l = (float)(r.left + p.x);
		client_rect.r = (float)(r.right + p.x);
		client_rect.b = (float)(r.bottom + p.y);
		client_rect.t = (float)(r.top + p.y);
		return window;
	}
	return CreateWindow("Prism3D", title, WS_OVERLAPPED, 0, 0, 0, 0, 0, 0, GetModuleHandle(0), 0);
}

P3_EXPORT HWND core_create_context_gwindow()
{
	gwindow = core_create_context_window();
	if (GetForegroundWindow() != gwindow) {
		DWORD foreground = GetWindowThreadProcessId(GetForegroundWindow(), 0);
		DWORD own = GetWindowThreadProcessId(gwindow, 0);
		if (foreground != own) {
			AttachThreadInput(foreground, own, TRUE);
			SetForegroundWindow(gwindow);
			AttachThreadInput(foreground, own, FALSE);
		} else
			SetForegroundWindow(gwindow);
	}
	SetActiveWindow(gwindow);
	ShowWindow(gwindow, SW_SHOWDEFAULT);
	UpdateWindow(gwindow);
	rend_pump_messages();
	ShowWindow(main_window, SW_MINIMIZE);
	ShowWindow(main_window, SW_HIDE);
	rend_pump_messages();
	return gwindow;
}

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

void core_destroy_main_window()
{
	CloseWindow(main_window);
	DestroyWindow(main_window);
}

void core_window_shutdown()
{
	core_destroy_main_window();
}
