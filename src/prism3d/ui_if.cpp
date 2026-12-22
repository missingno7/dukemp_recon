// C interface of the user interface manager. File name: ours. Function names: export table; the class and its members are named after
// the exported function that calls them.
#include "prism3d/srv.h"

class ui_window_t : public entity_t {  // a 3-D window is an entity
public:
	virtual void unk_v64();
	virtual void unk_v65();
	virtual void unk_v66();
	virtual void unk_v67();
	virtual void unk_v68();
	virtual void unk_v69();
	virtual void draw3d();         // vslot 70
	virtual void unk_v71();
	virtual void unk_v72();
	virtual void unk_v73();
	virtual void unk_v74();
	virtual void unk_v75();
	virtual void unk_v76();
	virtual void show(int on);     // vslot 77
	void set_parent(void *p);
};

class ui_mgr_t {
public:
	void command();
	ui_window_t *winsert_ptr(void *ptr, int panel, const char *name, int x, int y);
	ui_window_t *winsert_src(const char *src, int panel, const char *name, int x, int y);
	ui_window_t *winsert_str(const char *str, int panel, const char *name, int x, int y);
	void wremove(ui_window_t *w);
	void whide(ui_window_t *w);
	void wshow(ui_window_t *w, int on);
	void worder(ui_window_t *w, int order);
	void wfocus(ui_window_t *w);
	ui_window_t *wget(int panel, const char *name, int n);
	ui_window_t *wsearch(int panel, const char *name, int n);
	void pinsert(int panel, void *p);
	void premove(int panel);
	void set_splash(const char *name);
	void pshow(int i) { panel[i]->show(1); }
	void phide(int i) { panel[i]->show(0); }

	char unk_0[0x3d8];
	int phigh;               // 0x3d8
	char unk_3dc[0x40];
	ui_window_t *focused;    // 0x41c
	ui_window_t *panel[1];   // 0x420, count unknown
};

extern ui_mgr_t *ui_mgr;
static void (*ctrl_callback)();

P3_EXPORT void ui_command()
{
	ui_mgr->command();
}

P3_EXPORT ui_window_t *ui_winsert_ptr(void *ptr, int panel, const char *name, int x, int y)
{
	return ui_mgr->winsert_ptr(ptr, panel, name, x, y);
}

P3_EXPORT ui_window_t *ui_winsert_src(const char *src, int panel, const char *name, int x, int y)
{
	return ui_mgr->winsert_src(src, panel, name, x, y);
}

P3_EXPORT ui_window_t *ui_winsert_str(const char *str, int panel, const char *name, int x, int y)
{
	return ui_mgr->winsert_str(str, panel, name, x, y);
}

P3_EXPORT void ui_wremove(ui_window_t *w)
{
	if (w)
		ui_mgr->wremove(w);
}

P3_EXPORT void ui_whide(ui_window_t *w)
{
	if (w)
		ui_mgr->whide(w);
}

P3_EXPORT void ui_wshow(ui_window_t *w, int on)
{
	if (w)
		ui_mgr->wshow(w, on);
}

P3_EXPORT void ui_worder(ui_window_t *w, int order)
{
	if (w)
		ui_mgr->worder(w, order);
}

P3_EXPORT void ui_wfocus(ui_window_t *w)
{
	if (w)
		ui_mgr->wfocus(w);
}

P3_EXPORT ui_window_t *ui_wfocused()
{
	return ui_mgr->focused;
}

P3_EXPORT ui_window_t *ui_wget(int panel, const char *name, int n)
{
	return ui_mgr->wget(panel, name, n);
}

P3_EXPORT ui_window_t *ui_wsearch(int panel, const char *name, int n)
{
	return ui_mgr->wsearch(panel, name, n);
}

P3_EXPORT void ui_pinsert(int panel, void *p)
{
	ui_mgr->pinsert(panel, p);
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

P3_EXPORT ui_window_t *ui_pget(int panel)
{
	return ui_mgr->panel[panel];
}

P3_EXPORT int ui_phigh()
{
	return ui_mgr->phigh;
}

P3_EXPORT void ui_set_splash(const char *name)
{
	ui_mgr->set_splash(name);
}

P3_EXPORT ui_window_t *ui_winsert3d_src(entity_proc_t *world, void *parent, const char *script)
{
	ui_window_t *w = (ui_window_t *)srv_spawn_child_script(world, script, 0, 0);

	w->set_parent(parent);
	w->show(1);
	return w;
}

P3_EXPORT void ui_wremove3d(entity_proc_t *world, ui_window_t *w)
{
	srv_make_root(world, w);
	srv_kill(world, w);
}

void ui_begin_3d(vec3_t origin, vec3_t right, vec3_t up, float scale);
void ui_end_3d();

P3_EXPORT void ui_wdraw3d(ui_window_t *w, vec3_t origin, vec3_t right, vec3_t up, float scale)
{
	ui_begin_3d(origin, right, up, scale);
	w->draw3d();
	ui_end_3d();
}

P3_EXPORT void ui_set_ctrlcallback(void (*func)())
{
	ctrl_callback = func;
}

P3_EXPORT void (*ui_get_ctrlcallback())()
{
	return ctrl_callback;
}
