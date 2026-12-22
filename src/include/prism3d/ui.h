#ifndef PRISM3D_UI_H
#define PRISM3D_UI_H
// User interface manager. Class and member names: ours, after the exported functions that call them.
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

class ui_mgr_t {  // size 0x450
public:
	ui_mgr_t();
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
	ui_window_t *panel[5];   // 0x420
	char unk_434[0x1c];
};

extern ui_mgr_t *ui_mgr;

#endif
