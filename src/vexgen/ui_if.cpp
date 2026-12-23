// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_ui.h"

extern "C" { void (*ui_command)(); }
extern "C" { ui_window_e * (*ui_winsert_ptr)(const char *, const char *, int, const char *, ui_window_e *); }
extern "C" { ui_window_e * (*ui_winsert_src)(const char *, const char *, int, const char *, const char *); }
extern "C" { ui_window_e * (*ui_winsert_str)(const char *, const char *, int, const char *, const char *); }
extern "C" { void (*ui_wremove)(ui_window_e *); }
extern "C" { void (*ui_whide)(ui_window_e *); }
extern "C" { void (*ui_wshow)(ui_window_e *, int); }
extern "C" { void (*ui_worder)(ui_window_e *, int); }
extern "C" { ui_window_e * (*ui_wget)(const char *, const char *, int); }
extern "C" { ui_window_e * (*ui_wsearch)(const char *, ui_window_e **, int); }
extern "C" { void (*ui_wfocus)(ui_window_e *); }
extern "C" { ui_window_e * (*ui_wfocused)(); }
extern "C" { void (*ui_pinsert)(int, entity_t *); }
extern "C" { void (*ui_premove)(int); }
extern "C" { void (*ui_pshow)(int); }
extern "C" { void (*ui_phide)(int); }
extern "C" { ui_window_e * (*ui_pget)(int); }
extern "C" { int (*ui_phigh)(); }
extern "C" { void (*ui_set_splash)(ui_window_e *); }
extern "C" { void (*ui_set_ctrlcallback)(ui_ctrl_proc_t); }
extern "C" { ui_ctrl_proc_t (*ui_get_ctrlcallback)(); }
extern "C" { ui_window_e * (*ui_winsert3d_src)(entity_proc_t *, const char *, const char *); }
extern "C" { void (*ui_wremove3d)(entity_proc_t *, ui_window_e *); }
extern "C" { void (*ui_wdraw3d)(ui_window_e *, vec3_t, vec3_t, vec3_t, int); }

void ui_if_init(void *handle)
{
	ui_command = (void (*)())GetProcAddress((HMODULE)handle, "ui_command");
	ui_winsert_ptr = (ui_window_e * (*)(const char *, const char *, int, const char *, ui_window_e *))GetProcAddress((HMODULE)handle, "ui_winsert_ptr");
	ui_winsert_src = (ui_window_e * (*)(const char *, const char *, int, const char *, const char *))GetProcAddress((HMODULE)handle, "ui_winsert_src");
	ui_winsert_str = (ui_window_e * (*)(const char *, const char *, int, const char *, const char *))GetProcAddress((HMODULE)handle, "ui_winsert_str");
	ui_wremove = (void (*)(ui_window_e *))GetProcAddress((HMODULE)handle, "ui_wremove");
	ui_whide = (void (*)(ui_window_e *))GetProcAddress((HMODULE)handle, "ui_whide");
	ui_wshow = (void (*)(ui_window_e *, int))GetProcAddress((HMODULE)handle, "ui_wshow");
	ui_worder = (void (*)(ui_window_e *, int))GetProcAddress((HMODULE)handle, "ui_worder");
	ui_wget = (ui_window_e * (*)(const char *, const char *, int))GetProcAddress((HMODULE)handle, "ui_wget");
	ui_wsearch = (ui_window_e * (*)(const char *, ui_window_e **, int))GetProcAddress((HMODULE)handle, "ui_wsearch");
	ui_wfocus = (void (*)(ui_window_e *))GetProcAddress((HMODULE)handle, "ui_wfocus");
	ui_wfocused = (ui_window_e * (*)())GetProcAddress((HMODULE)handle, "ui_wfocused");
	ui_pinsert = (void (*)(int, entity_t *))GetProcAddress((HMODULE)handle, "ui_pinsert");
	ui_premove = (void (*)(int))GetProcAddress((HMODULE)handle, "ui_premove");
	ui_pshow = (void (*)(int))GetProcAddress((HMODULE)handle, "ui_pshow");
	ui_phide = (void (*)(int))GetProcAddress((HMODULE)handle, "ui_phide");
	ui_pget = (ui_window_e * (*)(int))GetProcAddress((HMODULE)handle, "ui_pget");
	ui_phigh = (int (*)())GetProcAddress((HMODULE)handle, "ui_phigh");
	ui_set_splash = (void (*)(ui_window_e *))GetProcAddress((HMODULE)handle, "ui_set_splash");
	ui_set_ctrlcallback = (void (*)(ui_ctrl_proc_t))GetProcAddress((HMODULE)handle, "ui_set_ctrlcallback");
	ui_get_ctrlcallback = (ui_ctrl_proc_t (*)())GetProcAddress((HMODULE)handle, "ui_get_ctrlcallback");
	ui_winsert3d_src = (ui_window_e * (*)(entity_proc_t *, const char *, const char *))GetProcAddress((HMODULE)handle, "ui_winsert3d_src");
	ui_wremove3d = (void (*)(entity_proc_t *, ui_window_e *))GetProcAddress((HMODULE)handle, "ui_wremove3d");
	ui_wdraw3d = (void (*)(ui_window_e *, vec3_t, vec3_t, vec3_t, int))GetProcAddress((HMODULE)handle, "ui_wdraw3d");
}
