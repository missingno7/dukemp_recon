// Window class and window procedure (0x26340-0x26c05). File name and names: ours.
#include <windows.h>
#undef RGB
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/main.h"

static HICON icon;

LRESULT WINAPI window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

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
