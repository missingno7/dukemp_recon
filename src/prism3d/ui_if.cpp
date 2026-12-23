// C interface of the user interface manager. File name: ours. Function names: export table; the class and its members are named after
// the exported function that calls them.
#include "prism3d/ui.h"

static ui_ctrl_func_t ctrl_callback;

P3_EXPORT void ui_command()
{
	ui_mgr->command();
}

P3_EXPORT ui_window_e *ui_winsert_ptr(const char *wclass, const char *name, int flags, const char *handler, ui_window_e *w)
{
	return ui_mgr->winsert_ptr(wclass, name, flags, handler, w);
}

P3_EXPORT ui_window_e *ui_winsert_src(const char *wclass, const char *name, int flags, const char *handler, const char *script)
{
	return ui_mgr->winsert_src(wclass, name, flags, handler, script);
}

P3_EXPORT ui_window_e *ui_winsert_str(const char *wclass, const char *name, int flags, const char *handler, const char *text)
{
	return ui_mgr->winsert_str(wclass, name, flags, handler, text);
}

P3_EXPORT void ui_wremove(ui_window_e *w)
{
	if (w)
		ui_mgr->wremove(w);
}

P3_EXPORT void ui_whide(ui_window_e *w)
{
	if (w)
		ui_mgr->whide(w);
}

P3_EXPORT void ui_wshow(ui_window_e *w, bool bottom)
{
	if (w)
		ui_mgr->wshow(w, bottom);
}

P3_EXPORT void ui_worder(ui_window_e *w, bool bottom)
{
	if (w)
		ui_mgr->worder(w, bottom);
}

P3_EXPORT void ui_wfocus(ui_window_e *w)
{
	if (w)
		ui_mgr->wfocus(w);
}

P3_EXPORT ui_window_e *ui_wfocused()
{
	return ui_mgr->focused;
}

P3_EXPORT ui_window_e *ui_wget(const char *wclass, const char *name, bool shown_only)
{
	return ui_mgr->wget(wclass, name, shown_only);
}

P3_EXPORT ui_window_e *ui_wsearch(const char *query, ui_window_e **found, int count)
{
	return ui_mgr->wsearch(query, found, count);
}

P3_EXPORT void ui_pinsert(int panel, ui_window_e *w)
{
	ui_mgr->pinsert(panel, w);
}

P3_EXPORT void ui_premove(int panel)
{
	ui_mgr->premove(panel);
}

P3_EXPORT void ui_pshow(int panel)
{
	ui_mgr->pshow(panel);
}

P3_EXPORT void ui_phide(int panel)
{
	ui_mgr->phide(panel);
}

P3_EXPORT ui_window_e *ui_pget(int panel)
{
	return ui_mgr->panel[panel];
}

P3_EXPORT int ui_phigh()
{
	return ui_mgr->phigh;
}

P3_EXPORT void ui_set_splash(ui_window_e *w)
{
	ui_mgr->set_splash(w);
}

P3_EXPORT ui_window_e *ui_winsert3d_src(entity_proc_t *world, const char *handler, const char *script)
{
	ui_window_e *w = (ui_window_e *)srv_spawn_child_script(world, script, 0, 0);

	w->set_handler(handler);
	w->vf_77(1);
	return w;
}

P3_EXPORT void ui_wremove3d(entity_proc_t *world, ui_window_e *w)
{
	srv_make_root(world, w);
	srv_kill(world, w);
}

void ui_begin_3d(vec3_t origin, vec3_t right, vec3_t up, bool face_camera);
void ui_end_3d();

P3_EXPORT void ui_wdraw3d(ui_window_e *w, vec3_t origin, vec3_t right, vec3_t up, bool face_camera)
{
	ui_begin_3d(origin, right, up, face_camera);
	w->vf_70();
	ui_end_3d();
}

P3_EXPORT void ui_set_ctrlcallback(ui_ctrl_func_t func)
{
	ctrl_callback = func;
}

P3_EXPORT ui_ctrl_func_t ui_get_ctrlcallback()
{
	return ctrl_callback;
}
