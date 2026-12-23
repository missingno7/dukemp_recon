// Main window: class, window procedure, render window (0x26320-0x26f54). One object: its variables stand mixed at 0xa2190-0xa21b0. File name and names: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <windows.h>
#undef RGB
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "prism3d/window.h"
#include <stdlib.h>
#include "p3/p3_math.h"

bool rend_set_active(bool active);

HWND main_hwnd;
HWND gwindow;
rect_t win_rect;
tagPOINT old_cursor_pos;
int wnd_lock;
HCURSOR wm_cursor;  // 4 bytes at 0xa21b0 that nothing refers to. Type and name ours
static HICON wnd_icon;
static inp_event_t *char_key;    // gets the characters of a key
static unsigned int text_length = 4;  // full: characters without a key are dropped

static inline void get_shift_state(inp_event_t *e)
{
	unsigned char keys[256];

	GetKeyboardState(keys);
	if (keys[VK_SHIFT] & 0x80)
		e->key.flags |= 3;
	if (keys[VK_CONTROL] & 0x80)
		e->key.flags |= 0x30;
	if (keys[VK_LMENU] & 0x80)
		e->key.flags |= 0xc;
}

LRESULT WINAPI window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	inp_event_t e;

	e.key.flags = 0;
	switch (message) {
	case WM_ACTIVATE:
		if (LOWORD(wparam)) {
			inp_set_active(true);
			SetActiveWindow(gwindow);
			SetFocus(gwindow);
			SetForegroundWindow(gwindow);
			ShowWindow(main_hwnd, SW_HIDE);
			return 0;
		}
		inp_set_active(false);
		inp_reset_impulses();
		return 0;

	case WM_ACTIVATEAPP:
		if (wnd_lock >= 0 && (window == gwindow || (rend_renderer_get_hw_state() && window == main_hwnd))) {
			if (LOWORD(wparam)) {
				inp_set_active(true);
				rend_set_active(false);
				SetActiveWindow(gwindow);
				SetFocus(gwindow);
				SetForegroundWindow(gwindow);
				ShowWindow(main_hwnd, SW_HIDE);
				return 0;
			}
			inp_set_active(false);
			inp_reset_impulses();
			rend_set_active(true);
			return 0;
		}
		break;

	case WM_WINDOWPOSCHANGED:
		if (window == gwindow) {
			WINDOWPOS *p = (WINDOWPOS *)lparam;
			win_rect.l = (float)p->x;
			win_rect.t = (float)p->y;
			win_rect.r = (float)(p->x + p->cx - 1);
			win_rect.b = (float)(p->y + p->cy - 1);
		}
		break;

	case WM_CLOSE:
		if (window != gwindow)
			return 0;
		cmd_execute("quit");
		return 0;

	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		if (inp_legacy && inp_active) {
			e.type = IE_KEY_DOWN;
			e.key.code = (((DWORD)lparam >> 16) & 0xff) + (((DWORD)lparam >> 17) & 0x80);
			e.key.unk_c = lparam & 0x40000000;
			e.key.flags = 0;
			get_shift_state(&e);
			if (inp_translate) {
				MSG m;

				char_key = &e;
				text_length = 0;
				LRESULT result = DefWindowProc(window, message, wparam, lparam);
				while (PeekMessage(&m, window, WM_CHAR, WM_CHAR, PM_REMOVE))
					DispatchMessage(&m);
				e.key.text[text_length] = '\0';
				inp_event(&e);
				return result;
			}
			e.key.text[text_length] = '\0';
			inp_event(&e);
		}
		break;

	case WM_KEYUP:
	case WM_SYSKEYUP:
		if (inp_legacy && inp_active) {
			e.type = IE_KEY_UP;
			e.key.code = (((DWORD)lparam >> 16) & 0xff) + (((DWORD)lparam >> 17) & 0x80);
			e.key.unk_c = 0;
			e.key.flags = 0;
			e.key.text[0] = '\0';
			get_shift_state(&e);
			inp_event(&e);
		}
		break;

	case WM_CHAR:
		if (text_length < sizeof(e.key.text))
			char_key->key.text[text_length++] = (char)wparam;
		break;

	case WM_SYSCOMMAND:
		if (wparam == SC_SCREENSAVE)
			return 0;
		if (wparam == SC_KEYMENU)
			return 0;
		break;

	case WM_MOUSEMOVE:
		if (!inp_active)
			break;
		if (!inp_get_mouse_state()) {
			if (inp_legacy) {
				e.type = IE_MOUSE_POS;
				e.mouse.x = (float)LOWORD(lparam);
				e.mouse.y = (float)HIWORD(lparam);
				inp_event(&e);
			}
		} else {
			POINT pos;

			pos.x = LOWORD(lparam);
			pos.y = HIWORD(lparam);
			ClientToScreen(gwindow, &pos);
			if (inp_legacy) {
				e.type = IE_MOUSE_MOVE;
				e.mouse.x = (float)(pos.x - old_cursor_pos.x);
				e.mouse.y = (float)(pos.y - old_cursor_pos.y);
				inp_event(&e);
			}
			old_cursor_pos = pos;
		}
		break;

	case WM_LBUTTONDOWN:
		if (inp_legacy && inp_active) {
			e.type = IE_BUTTON_DOWN;
			e.button.button = 0;
			e.button.device = 0;
			e.key.text[0] = '\0';
			inp_event(&e);
		}
		break;

	case WM_MBUTTONDOWN:
		if (inp_legacy && inp_active) {
			e.type = IE_BUTTON_DOWN;
			e.button.button = 1;
			e.button.device = 0;
			e.key.text[0] = '\0';
			inp_event(&e);
		}
		break;

	case WM_RBUTTONDOWN:
		if (inp_legacy && inp_active) {
			e.type = IE_BUTTON_DOWN;
			e.button.button = 2;
			e.button.device = 0;
			e.key.text[0] = '\0';
			inp_event(&e);
		}
		break;

	case WM_LBUTTONUP:
		if (inp_legacy && inp_active) {
			e.type = IE_BUTTON_UP;
			e.button.button = 0;
			e.button.device = 0;
			e.key.text[0] = '\0';
			inp_event(&e);
		}
		break;

	case WM_MBUTTONUP:
		if (inp_legacy && inp_active) {
			e.type = IE_BUTTON_UP;
			e.button.button = 1;
			e.button.device = 0;
			e.key.text[0] = '\0';
			inp_event(&e);
		}
		break;

	case WM_RBUTTONUP:
		if (inp_legacy && inp_active) {
			e.type = IE_BUTTON_UP;
			e.button.button = 2;
			e.button.device = 0;
			e.key.text[0] = '\0';
			inp_event(&e);
		}
		break;

	case 0x20a:  // WM_MOUSEWHEEL
		if (inp_active) {
			e.type = (short)HIWORD(wparam) > 0 ? IE_WHEEL_UP : IE_WHEEL_DOWN;
			inp_event(&e);
			inp_event(&e);
		}
		break;

	case WM_ENTERSIZEMOVE:
		inp_set_active(false);
		break;

	case WM_EXITSIZEMOVE:
		inp_set_active(true);
		break;

	case WM_ERASEBKGND:  // has an entry of its own in the jump table that leads to the common end
		goto done;
	}
done:
	return DefWindowProc(window, message, wparam, lparam);
}

bool core_check_system()
{
	return true;
}

bool core_register_window_class()
{
	cvar_t *v = cvar_get("ICON");
	if (v) {
		wnd_icon = (HICON)LoadImage(0, v->get_string(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
		if (!wnd_icon)
			wnd_icon = LoadIcon(GetModuleHandle(0), "Prism3D");
	} else
		wnd_icon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(1));

	WNDCLASS wc;
	memset(&wc, 0, sizeof(wc));
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc = window_proc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = GetModuleHandle(0);
	wc.hIcon = wnd_icon;
	wc.hCursor = LoadCursor(GetModuleHandle(0), MAKEINTRESOURCE(1));
	wc.hbrBackground = 0;
	wc.lpszMenuName = "Prism3D";
	wc.lpszClassName = "Prism3D";
	RegisterClass(&wc);
	return true;
}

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
		win_rect.l = (float)(r.left + p.x);
		win_rect.r = (float)(r.right + p.x);
		win_rect.b = (float)(r.bottom + p.y);
		win_rect.t = (float)(r.top + p.y);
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
	ShowWindow(main_hwnd, SW_MINIMIZE);
	ShowWindow(main_hwnd, SW_HIDE);
	rend_pump_messages();
	return gwindow;
}

P3_EXPORT void core_destroy_context_gwindow(HWND window)
{
	rend_pump_messages();
	DestroyWindow(window);
	ShowWindow(main_hwnd, SW_MINIMIZE);
	gwindow = 0;
	rend_pump_messages();
}

bool core_create_main_window()
{
	main_hwnd = core_create_context_window();
	if (!main_hwnd) {
		error("<sys> create_window: failed");
		return false;
	}
	message("<sys> create_window: OK ...");
	return true;
}

void core_update_main_window()
{
	UpdateWindow(main_hwnd);
}

void wm_set_client_rect(int x, int y, int width, int height)
{
	win_rect.l = (float)x;
	win_rect.r = (float)(x + width);
	win_rect.b = (float)(y + height);
	win_rect.t = (float)y;
}

void core_destroy_main_window()
{
	CloseWindow(main_hwnd);
	DestroyWindow(main_hwnd);
}

void core_window_shutdown()
{
	core_destroy_main_window();
}
