// The window and its events for prism3d; takes the place of src/prism3d/wndproc.cpp and gives the functions of port/include/windows.h that
// belong to it. What an event does to the engine is as in window_proc there, but
// keys and pointer always come this way (inp_legacy does not matter): port/platform/input.cpp has only gamepads. SDL is behind port.h.
#include <windows.h>
#undef RGB
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "prism3d/window.h"
#include "port.h"

bool rend_set_active(bool active);
bool port_script(port_event_t *e);  // check.cpp

HWND main_hwnd;  // the port has no hidden main window: any value but 0
HWND gwindow;
rect_t win_rect;
tagPOINT old_cursor_pos;
int wnd_lock;

static void key(const port_event_t &p)
{
	inp_event_t e;

	if (!inp_active)
		return;
	memset(&e, 0, sizeof(e));
	e.type = p.type == PE_KEY_DOWN ? IE_KEY_DOWN : IE_KEY_UP;
	e.key.code = p.code;
	e.key.unk_c = p.repeat ? 0x40000000 : 0;
	e.key.flags = (p.shift ? 3 : 0) | (p.ctrl ? 0x30 : 0) | (p.alt ? 0xc : 0);
	if (p.type == PE_KEY_DOWN && inp_translate)
		memcpy(e.key.text, p.text, sizeof(e.key.text));
	inp_event(&e);
}

static void pointer(const port_event_t &p)
{
	inp_event_t e;

	if (!inp_active)
		return;
	memset(&e, 0, sizeof(e));
	if (inp_get_mouse_state()) {
		e.type = IE_MOUSE_MOVE;
		e.mouse.x = (float)p.dx;
		e.mouse.y = (float)p.dy;
	} else {
		e.type = IE_MOUSE_POS;
		e.mouse.x = (float)p.x;
		e.mouse.y = (float)p.y;
	}
	inp_event(&e);
}

static void handle(const port_event_t &p)
{
	inp_event_t e;

	switch (p.type) {
	case PE_KEY_DOWN:
	case PE_KEY_UP:
		key(p);
		break;
	case PE_BUTTON_DOWN:
	case PE_BUTTON_UP:
		if (inp_active) {
			memset(&e, 0, sizeof(e));
			e.type = p.type == PE_BUTTON_DOWN ? IE_BUTTON_DOWN : IE_BUTTON_UP;
			e.button.button = p.code;
			inp_event(&e);
		}
		break;
	case PE_POINTER:
		pointer(p);
		break;
	case PE_WHEEL:
		if (inp_active) {
			memset(&e, 0, sizeof(e));
			e.type = p.code > 0 ? IE_WHEEL_UP : IE_WHEEL_DOWN;
			inp_event(&e);
			inp_event(&e);
		}
		break;
	case PE_FOCUS:
		if (wnd_lock >= 0) {
			inp_set_active(true);
			rend_set_active(false);
		}
		break;
	case PE_BLUR:
		if (wnd_lock >= 0) {
			inp_set_active(false);
			inp_reset_impulses();
			rend_set_active(true);
		}
		break;
	case PE_RECT:
		win_rect.l = (float)p.x;
		win_rect.t = (float)p.y;
		win_rect.r = (float)(p.x + p.dx - 1);
		win_rect.b = (float)(p.y + p.dy - 1);
		break;
	case PE_CLOSE:
		cmd_execute("quit");
		break;
	}
}

// The loops of the engine that empty the queue of messages come here; the events are handled at once, so there is never a message for them.
BOOL PeekMessage(MSG *, HWND, unsigned int, unsigned int, unsigned int)
{
	port_event_t e;

	while (port_next_event(&e) || port_script(&e))
		handle(e);
	return FALSE;
}

// While the pointer is grabbed only its way counts, so the place where Windows would put it does not matter.
void GetCursorPos(POINT *p) { *p = old_cursor_pos; }
void SetCursorPos(int, int) {}
void ShowCursor(BOOL on) { port_pointer_grab(!on); }
void SetCapture(HWND) {}
void ReleaseCapture() {}

void GetWindowRect(HWND, RECT *r)  // rend_if.cpp asks for the size of the screen
{
	r->left = r->top = 0;
	port_screen_size(&r->right, &r->bottom);
}

bool core_check_system() { return true; }
bool core_register_window_class() { return true; }

P3_EXPORT HWND core_create_context_window()
{
	cvar_t *v = cvar_get("TITLE");

	return port_window_open(v ? v->get_string() : "Prism3D Engine");
}

P3_EXPORT HWND core_create_context_gwindow()
{
	gwindow = core_create_context_window();
	rend_pump_messages();
	return gwindow;
}

P3_EXPORT void core_destroy_context_gwindow(HWND)
{
	rend_pump_messages();
	port_window_close();
	gwindow = 0;
}

bool core_create_main_window()
{
	main_hwnd = (HWND)&main_hwnd;
	return true;
}

void core_update_main_window() {}

void wm_set_client_rect(int x, int y, int width, int height)
{
	win_rect.l = (float)x;
	win_rect.r = (float)(x + width);
	win_rect.b = (float)(y + height);
	win_rect.t = (float)y;
}

void core_window_shutdown() {}
