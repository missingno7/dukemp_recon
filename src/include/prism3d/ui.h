#ifndef PRISM3D_UI_H
#define PRISM3D_UI_H
// User interface manager. Class and member names: ours, after the exported functions that call them. The window classes are those of
// the game module (names from its class registration).
#include "prism3d/srv.h"
#include "prism3d/inp.h"
#include "prism3d/process.h"
#include "p3/p3_evalue.h"
#define GAME_GAME_H  // the declarations of the game module itself are not wanted here
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_handler_e.h"

// ui_window_e::field_208, the letters behind the command `ui'
enum {
	UIW_MODAL = 0x01,        // m
	UIW_VIEW = 0x02,         // v: hides the pointer
	UIW_NO_LOCK = 0x04,      // l: the game keeps its keys
	UIW_TOPMOST = 0x08,      // t
	UIW_BOTTOMMOST = 0x10,   // b
	UIW_NO_FOCUS = 0x20,     // f
	UIW_KEY_WATCHER = 0x40   // k: gets the keys without the focus
};

enum { UIE_NONE, UIE_POINTER, UIE_KEY, UIE_JOY };
enum { UIN_FOCUS = 0x68, UIN_UNFOCUS = 0x69, UIN_ATTACH = 0x64, UIN_DETACH = 0x65 };

struct ui_event_t {  // size 0x14
	int type;
	union {
		struct {
			float x, y;
			int button;        // 0xc, 0: only moved
			bool down;         // 0x10
		} pointer;
		inp_message_t key;
		struct {
			bool dir[4];       // 0x4
			bool down;         // 0x8
			int buttons;       // 0xc
		} joy;
	};
};

struct ui_search_t;

class ui_mgr_t : public entity_proc_t {  // size 0x450; the process calls itself "__ui_proc"
public:
	ui_mgr_t();
	virtual ~ui_mgr_t();
	virtual void handler();
	virtual void system();
	void command();
	bool premove(int panel);
	void pinsert(int panel, ui_window_e *w);
	ui_window_e *winsert_ptr(const char *wclass, const char *name, int flags, const char *handler, ui_window_e *w);
	ui_window_e *winsert_src(const char *wclass, const char *name, int flags, const char *handler, const char *script);
	ui_window_e *winsert_str(const char *wclass, const char *name, int flags, const char *handler, const char *text);
	bool wknown(ui_window_e *w);
	void wremove(ui_window_e *w);
	void whide(ui_window_e *w);
	void link_hidden(ui_window_e *w);
	void link_shown(ui_window_e *w, bool bottom);
	void wfocus(ui_window_e *w);
	void wshow(ui_window_e *w, bool bottom);
	void worder(ui_window_e *w, bool bottom);
	ui_window_e *wget(const char *wclass, const char *name, bool shown_only);
	ui_window_e *search_list(vptrlist_t *list, ui_search_t *q, ui_window_e **found, int count);
	ui_window_e *wsearch(const char *query, ui_window_e **found, int count);
	void lock_keys();
	void unlock_keys();
	ui_event_t *put_event();
	ui_event_t *get_event();
	void set_splash(ui_window_e *w);
	void special(const char *cmd, const char *parameters);
	void print_list(vptrlist_t *list);
	void pshow(int i) { panel[i]->vf_77(1); }
	void phide(int i) { panel[i]->vf_77(0); }

	int phigh;               // 0x3d8
	vptrlist_t shown;        // 0x3dc
	vptrlist_t hidden;       // 0x3f0
	bmem_manager window_mm;  // 0x404
	ui_window_e *splash;     // 0x418
	ui_window_e *focused;    // 0x41c
	ui_window_e *panel[5];   // 0x420
	float cursor_x;          // 0x434
	float cursor_y;
	bool joy[4];             // 0x43c, directions of the last message
	int key_locks;           // 0x440
	int event_read;          // 0x444
	int event_write;         // 0x448
	ui_event_t *events;      // 0x44c, 256 of them
};

extern ui_mgr_t *ui_mgr;

typedef int (*ui_ctrl_func_t)(ui_event_t *);

P3_EXPORT void ui_command();
P3_EXPORT void ui_set_ctrlcallback(ui_ctrl_func_t func);

#endif
