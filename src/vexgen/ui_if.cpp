// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_ui.h"

extern "C" { void (*ui_command)(); }
extern "C" { void (*ui_winsert_ptr)(); }
extern "C" { void (*ui_winsert_src)(); }
extern "C" { void (*ui_winsert_str)(); }
extern "C" { void (*ui_wremove)(); }
extern "C" { void (*ui_whide)(); }
extern "C" { void (*ui_wshow)(); }
extern "C" { void (*ui_worder)(); }
extern "C" { void (*ui_wget)(); }
extern "C" { void (*ui_wsearch)(); }
extern "C" { void (*ui_wfocus)(); }
extern "C" { void (*ui_wfocused)(); }
extern "C" { void (*ui_pinsert)(); }
extern "C" { void (*ui_premove)(); }
extern "C" { void (*ui_pshow)(); }
extern "C" { void (*ui_phide)(); }
extern "C" { void (*ui_pget)(); }
extern "C" { void (*ui_phigh)(); }
extern "C" { void (*ui_set_splash)(); }
extern "C" { void (*ui_set_ctrlcallback)(); }
extern "C" { void (*ui_get_ctrlcallback)(); }
extern "C" { void (*ui_winsert3d_src)(); }
extern "C" { void (*ui_wremove3d)(); }
extern "C" { void (*ui_wdraw3d)(); }

void ui_if_init(void *handle)
{
	ui_command = (void (*)())GetProcAddress((HMODULE)handle, "ui_command");
	ui_winsert_ptr = (void (*)())GetProcAddress((HMODULE)handle, "ui_winsert_ptr");
	ui_winsert_src = (void (*)())GetProcAddress((HMODULE)handle, "ui_winsert_src");
	ui_winsert_str = (void (*)())GetProcAddress((HMODULE)handle, "ui_winsert_str");
	ui_wremove = (void (*)())GetProcAddress((HMODULE)handle, "ui_wremove");
	ui_whide = (void (*)())GetProcAddress((HMODULE)handle, "ui_whide");
	ui_wshow = (void (*)())GetProcAddress((HMODULE)handle, "ui_wshow");
	ui_worder = (void (*)())GetProcAddress((HMODULE)handle, "ui_worder");
	ui_wget = (void (*)())GetProcAddress((HMODULE)handle, "ui_wget");
	ui_wsearch = (void (*)())GetProcAddress((HMODULE)handle, "ui_wsearch");
	ui_wfocus = (void (*)())GetProcAddress((HMODULE)handle, "ui_wfocus");
	ui_wfocused = (void (*)())GetProcAddress((HMODULE)handle, "ui_wfocused");
	ui_pinsert = (void (*)())GetProcAddress((HMODULE)handle, "ui_pinsert");
	ui_premove = (void (*)())GetProcAddress((HMODULE)handle, "ui_premove");
	ui_pshow = (void (*)())GetProcAddress((HMODULE)handle, "ui_pshow");
	ui_phide = (void (*)())GetProcAddress((HMODULE)handle, "ui_phide");
	ui_pget = (void (*)())GetProcAddress((HMODULE)handle, "ui_pget");
	ui_phigh = (void (*)())GetProcAddress((HMODULE)handle, "ui_phigh");
	ui_set_splash = (void (*)())GetProcAddress((HMODULE)handle, "ui_set_splash");
	ui_set_ctrlcallback = (void (*)())GetProcAddress((HMODULE)handle, "ui_set_ctrlcallback");
	ui_get_ctrlcallback = (void (*)())GetProcAddress((HMODULE)handle, "ui_get_ctrlcallback");
	ui_winsert3d_src = (void (*)())GetProcAddress((HMODULE)handle, "ui_winsert3d_src");
	ui_wremove3d = (void (*)())GetProcAddress((HMODULE)handle, "ui_wremove3d");
	ui_wdraw3d = (void (*)())GetProcAddress((HMODULE)handle, "ui_wdraw3d");
}
