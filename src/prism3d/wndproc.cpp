// Window class and window procedure (0x26340-0x26c05). File name and names: ours.
#include <windows.h>
#undef RGB
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "prism3d/window.h"

bool rend_set_active(bool active);

static HICON icon;
static inp_event_t *key_event;    // gets the characters of a key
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
			ShowWindow(main_window, SW_HIDE);
			return 0;
		}
		inp_set_active(false);
		inp_reset_impulses();
		return 0;

	case WM_ACTIVATEAPP:
		if (wm_lock >= 0 && (window == gwindow || (rend_renderer_get_hw_state() && window == main_window))) {
			if (LOWORD(wparam)) {
				inp_set_active(true);
				rend_set_active(false);
				SetActiveWindow(gwindow);
				SetFocus(gwindow);
				SetForegroundWindow(gwindow);
				ShowWindow(main_window, SW_HIDE);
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
			client_rect.l = (float)p->x;
			client_rect.t = (float)p->y;
			client_rect.r = (float)(p->x + p->cx - 1);
			client_rect.b = (float)(p->y + p->cy - 1);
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

				key_event = &e;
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
			key_event->key.text[text_length++] = (char)wparam;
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
				e.mouse.x = (float)(pos.x - cursor_pos.x);
				e.mouse.y = (float)(pos.y - cursor_pos.y);
				inp_event(&e);
			}
			cursor_pos = pos;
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
		icon = (HICON)LoadImage(0, v->get_string(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
		if (!icon)
			icon = LoadIcon(GetModuleHandle(0), "Prism3D");
	} else
		icon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(1));

	WNDCLASS wc;
	memset(&wc, 0, sizeof(wc));
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc = window_proc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = GetModuleHandle(0);
	wc.hIcon = icon;
	wc.hCursor = LoadCursor(GetModuleHandle(0), MAKEINTRESOURCE(1));
	wc.hbrBackground = 0;
	wc.lpszMenuName = "Prism3D";
	wc.lpszClassName = "Prism3D";
	RegisterClass(&wc);
	return true;
}
