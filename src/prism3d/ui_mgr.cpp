// User interface manager: windows, panels, focus, events, the command `ui' (0x22420-0x23db0). File name: ours.
#include <string.h>
#include "prism3d/prism3d.h"
#include "prism3d/new.h"
#include "prism3d/cmd.h"
#include "prism3d/main.h"
#include "prism3d/rend.h"
#include "p3/p3_system.h"
#include "prism3d/ui.h"

enum { EVENTS = 256 };
enum { SC_TAB = 0x0f, SC_ENTER = 0x1c, SC_PAD_ENTER = 0x9c, SC_UP = 0xc8, SC_LEFT = 0xcb, SC_RIGHT = 0xcd, SC_DOWN = 0xd0 };
enum { UIC_PRESS = 0x01, UIC_RELEASE = 0x02, UIC_LEFT = 0x04, UIC_RIGHT = 0x08, UIC_UP = 0x10, UIC_DOWN = 0x20, UIC_NEXT = 0x40, UIC_PREV = 0x80 };

struct ui_search_t {
	bool by_visible, visible;
	bool by_active, active;
	bool by_name, by_wclass;
	bool by_name_start, by_wclass_start;
	char name[1024];
	char wclass[1024];
	char name_start[1024];
	char wclass_start[1024];
};

static cmd_t ui_cmd = { "ui", ui_command };

// What an event means for the controls.
int ui_control(ui_event_t *ev)
{
	int control = 0;

	if (ev->type == UIE_KEY) {
		if (!ev->key.key.flags) {
			short code = ev->key.key.code;
			if (ev->key.down) {
				if (ev->key.key.code == SC_TAB)
					control = UIC_NEXT;
				else if (ev->key.key.code == SC_ENTER || ev->key.key.code == SC_PAD_ENTER)
					control = UIC_PRESS;
			} else {
				if (ev->key.key.code == SC_ENTER || ev->key.key.code == SC_PAD_ENTER)
					control = UIC_RELEASE;
				else if (ev->key.key.code == SC_LEFT)
					control = UIC_LEFT;
				else if (ev->key.key.code == SC_RIGHT)
					control = UIC_RIGHT;
				else if (ev->key.key.code == SC_UP)
					control = UIC_UP;
				else if (ev->key.key.code == SC_DOWN)
					control = UIC_DOWN;
			}
		} else if ((ev->key.key.flags & 3) && ev->key.down && ev->key.key.code == SC_TAB)
			control = UIC_PREV;
	}
	if (ev->type == UIE_POINTER && (ev->pointer.button & 1)) {
		if (ev->pointer.down)
			control |= UIC_PRESS;
		else
			control |= UIC_RELEASE;
	}
	if (ev->type == UIE_JOY) {
		if (ev->joy.buttons & 1) {
			if (ev->joy.down)
				control |= UIC_PRESS;
			else
				control |= UIC_RELEASE;
		} else if (ev->joy.buttons & 2) {
			if (ev->joy.down)
				control |= UIC_NEXT;
		} else if (ev->joy.buttons & 4) {
			if (ev->joy.down)
				control |= UIC_PREV;
		}
		if (ev->joy.dir[0])
			control |= UIC_LEFT;
		else if (ev->joy.dir[1])
			control |= UIC_RIGHT;
		else if (ev->joy.dir[2])
			control |= UIC_UP;
		else if (ev->joy.dir[3])
			control |= UIC_DOWN;
	}
	return control;
}

ui_mgr_t::ui_mgr_t()
{
	set_name("__ui_proc");
	priority = -3;
	cursor_y = cursor_x = -2.0f;
	joy[0] = joy[1] = joy[2] = joy[3] = false;
	splash = 0;
	focused = 0;
	event_read = 0;
	event_write = 0;
	key_locks = 0;
	events = (ui_event_t *)mem_sys_alloc(EVENTS * sizeof(ui_event_t));
	memset(events, 0, EVENTS * sizeof(ui_event_t));
	cmd_register_command(&ui_cmd);
	phigh = 0;
	process_get("__rend_proc")->lock();
	process_get("__inp_proc")->lock();
	process_get("__snd_proc")->lock();
	shown.init_mm(64, &window_mm);
	hidden.init_mm(64, &window_mm);
	for (int i = 0; i < 5; i++)
		panel[i] = 0;
	is_server = 1;
	ui_set_ctrlcallback(ui_control);
}

ui_mgr_t::~ui_mgr_t()
{
	process_get("__rend_proc")->unlock();
	process_get("__inp_proc")->unlock();
	process_get("__snd_proc")->unlock();
	mem_sys_free(events);
}

void ui_mgr_t::command()
{
	if (cmd_argc() <= 1) {
		error("<ui> bad command arg 0");
		return;
	}
	if (cmd_argv()[1][0] == '?' && !cmd_argv()[1][1]) {
		message("\\yui command[[:flags] [name[:class[:handler]] [\"parameters\"]]]");
		message("\\rcommand");
		message("'s'(how)    - shows a window. Parameters [ui_script [xpos ypos]] ");
		message("'h'(ide)    - hides a window");
		message("'t'(oggle)  - toggles window. For parameters see 's'");
		message("'i'(nsert)  - inserts a window. For parameters see 's'");
		message("'r'(emove)  - removes a window");
		message("'c'(ommand) - commands ui component. Parameters [component_name parameters]");
		message("\\rflags");
		message("'v'(iew)   - hides a pointer atop this window");
		message("'l'(ock 0) - doesn't lock input when showing this window");
		message("'m'(odular)- makes a window modular");
		message("'f'(ocus 0)- doesn't grab focus when showing this window");
		message("'k'(eywtch)- create as 'keywatcher'");
		message("'t'(opmost)- create as topmost");
		message("'b'(ottomm)- create as bottommost");
		return;
	}

	int flags = 0;
	char *what;
	char *p = strchr(cmd_argv()[1], ':');
	if (p) {
		*p = '\0';
		what = cmd_argv()[1];
		for (const char *s = p + 1; *s; s++) {
			switch (*s) {
			case 'v':
				flags |= UIW_VIEW;
				break;
			case 'm':
				flags |= UIW_MODAL;
				break;
			case 'l':
				flags |= UIW_NO_LOCK;
				break;
			case 'f':
				flags |= UIW_NO_FOCUS;
				break;
			case 'k':
				flags |= UIW_KEY_WATCHER;
				break;
			case 't':
				flags |= UIW_TOPMOST;
				break;
			case 'b':
				flags |= UIW_BOTTOMMOST;
				break;
			}
		}
	} else
		what = cmd_argv()[1];

	if (*what == '!') {
		special(what, cmd_argc() > 2 ? cmd_argv()[2] : "");
		return;
	}
	if (cmd_argc() <= 2) {
		error("<ui> bad command arg 1");
		return;
	}

	char *name;
	char *wclass = 0;
	char *handler = 0;
	p = strchr(cmd_argv()[2], ':');
	if (p) {
		*p = '\0';
		name = cmd_argv()[2];
		p++;
		char *q = strchr(p, ':');
		if (q) {
			*q++ = '\0';
			wclass = p;
			handler = q;
		} else if (*p)
			wclass = p;
	} else
		name = cmd_argv()[2];

	char *parameters = 0;
	if (cmd_argc() > 3)
		parameters = cmd_argv()[3];

	arg_t args;
	if (!stricmp(what, "i")) {
		if (wget(wclass, name, false))
			error("<ui> (i) %s:%s already exists", name, wclass);
		else
			winsert_src(wclass, name, flags, handler, parameters);
	} else if (!stricmp(what, "r")) {
		ui_window_e *w = wget(wclass, name, false);
		if (!w)
			error("<ui> (r) %s:%s does not exist", name, wclass);
		else
			wremove(w);
	} else if (!stricmp(what, "s")) {
		args.argc = 0;
		if (parameters)
			args.separate(parameters, ' ', -1, true, false);
		ui_window_e *w = wget(wclass, name, false);
		if (!w) {
			if (parameters)
				w = winsert_src(wclass, name, flags, handler, args.argv[0]);
			if (!w) {
				error("<ui> (s) %s:%s could not be created/found", name, wclass);
				return;
			}
		}
		if (args.argc >= 3) {
			float x = v_atof(args.argv[1]);
			float y = v_atof(args.argv[2]);
			w->vf_88(w->from_x(x), w->from_y(y));
		}
		wshow(w, false);
	} else if (!stricmp(what, "h")) {
		if (wclass && !*wclass)
			wclass = 0;
		if (name && !*name)
			name = 0;
		ui_window_e *w = wget(wclass, name, true);
		if (!w)
			error("<ui> (h) %s:%s was not found", name, wclass);
		else
			whide(w);
	} else if (!stricmp(what, "t")) {
		args.argc = 0;
		if (parameters)
			args.separate(parameters, ' ', -1, true, false);
		ui_window_e *w = wget(wclass, name, false);
		if (!w) {
			if (parameters)
				w = winsert_src(wclass, name, flags, handler, args.argv[0]);
			if (!w) {
				error("<ui> (t) %s:%s could not be created/found", name, wclass);
				return;
			}
		}
		if (w->is_visible()) {
			whide(w);
			return;
		}
		if (args.argc >= 3) {
			float x = v_atof(args.argv[1]);
			float y = v_atof(args.argv[2]);
			w->vf_88(w->from_x(x), w->from_y(y));
		}
		wshow(w, false);
	} else if (!stricmp(what, "c")) {
		if (*name && *name == '!')
			special(name, parameters);
		else {
			ui_window_e *w = wget(wclass, name, false);
			if (w)
				w->vf_72(parameters);
		}
	}
}

void ui_mgr_t::system()
{
	if (pending_signal == GSIG_term) {
		vptrlist_t::node_t *node;
		while ((node = shown.get_first()) != 0)
			wremove((ui_window_e *)node->ptr);
		while ((node = hidden.get_first()) != 0)
			wremove((ui_window_e *)node->ptr);
		for (int i = 0; i < phigh; i++)
			premove(i);
		pml_shutdown();
	}
	entity_proc_t::system();
}

void ui_mgr_t::handler()
{
	float x, y;
	int count;
	ui_event_t *ev;
	vptrlist_t::node_t *node;
	int i;

	entity_proc_t::handler();
	if (rend_renderer_get_hw_state() || pending_signal)
		return;
	rend_set_time((float)loc_time);
	inp_cursor_info(&x, &y);
	if (x != cursor_x || y != cursor_y) {
		cursor_x = x;
		cursor_y = y;
		ev = put_event();
		ev->type = UIE_POINTER;
		ev->pointer.x = cursor_x;
		ev->pointer.y = cursor_y;
		ev->pointer.button = 0;
	}
	inp_message_t *m = inp_get_messages(&count);
	while (count--) {
		switch (m->type) {
		case IM_JOY:
			ev = put_event();
			ev->type = UIE_JOY;
			ev->joy.buttons = m->joy.buttons;
			ev->joy.down = m->down;
			ev->joy.dir[0] = !joy[0] && m->joy.left;
			ev->joy.dir[1] = !joy[1] && m->joy.right;
			ev->joy.dir[2] = !joy[2] && m->joy.up;
			ev->joy.dir[3] = !joy[3] && m->joy.down;
			joy[0] = m->joy.left;
			joy[1] = m->joy.right;
			joy[2] = m->joy.up;
			joy[3] = m->joy.down;
			break;
		case IM_MOUSE:
			ev = put_event();
			ev->type = UIE_POINTER;
			ev->pointer.x = cursor_x;
			ev->pointer.y = cursor_y;
			ev->pointer.down = m->down;
			ev->pointer.button = m->buttons;
			break;
		case IM_KEY:
			ev = put_event();
			ev->type = UIE_KEY;
			ev->key = *m;
			break;
		}
		m++;
	}

	while ((ev = get_event()) != 0) {
		for (i = 0; i < phigh && ev->type; i++) {
			if (panel[i] && panel[i]->is_visible() && ev->type == UIE_POINTER && !ev->pointer.button)
				panel[i]->vf_88(ev->pointer.x + 1.0f, ev->pointer.y - 1.0f);
		}
		if (ev->type != UIE_KEY && ev->type != UIE_JOY) {
			bool taken = false;
			for (node = shown.get_first(); node && ev->type; node = node->next) {
				ui_window_e *w = (ui_window_e *)node->ptr;
				if (ev->type == UIE_POINTER && !taken)
					w->vf_78(ev);
				if (w->mouse_view)
					taken = true;
				if (w->field_208 & UIW_MODAL)
					break;
			}
		} else {
			for (node = shown.get_first(); node && ev->type; node = node->next) {
				ui_window_e *w = (ui_window_e *)node->ptr;
				if (w->field_208 & UIW_KEY_WATCHER)
					w->vf_78(ev);
			}
			if (focused)
				focused->vf_78(ev);
		}
	}

	if (splash) {
		bool hide = false;
		if (!splash->is_visible()) {
			wshow(splash, false);
			hide = true;
		}
		splash->vf_70();
		if (hide)
			whide(splash);
	} else {
		for (node = shown.get_last(); node; node = node->prev)
			((ui_window_e *)node->ptr)->vf_70();
		for (i = 0; i < phigh; i++) {
			if (panel[i] && panel[i]->is_visible())
				panel[i]->vf_70();
		}
	}
}

bool ui_mgr_t::premove(int i)
{
	if (!panel[i])
		return false;
	panel[i]->refs--;
	kill(panel[i]);
	panel[i] = 0;
	while (phigh && !panel[phigh - 1])
		phigh--;
	return true;
}

void ui_mgr_t::pinsert(int i, ui_window_e *w)
{
	ui_event_t ev;

	ev.type = UIE_POINTER;
	ev.pointer.x = 0.0f;
	ev.pointer.y = 0.0f;
	ev.pointer.button = 0;
	premove(i);
	w->refs++;
	w->vf_78(&ev);
	panel[i] = w;
	if (i >= phigh)
		phigh = i + 1;
}

ui_window_e *ui_mgr_t::winsert_ptr(const char *wclass, const char *name, int flags, const char *handler, ui_window_e *w)
{
	w->refs++;
	if (name)
		entity_base_t::evd_name.set(w, &entity_base_t::evd_name, 0, name);
	if (wclass)
		ui_window_e::evd_wclass.set(w, &ui_window_e::evd_wclass, 0, wclass);
	w->set_handler(handler);
	w->field_208 = flags;
	w->set_active(false);
	link_hidden(w);
	return w;
}

ui_window_e *ui_mgr_t::winsert_src(const char *wclass, const char *name, int flags, const char *handler, const char *script)
{
	ui_window_e *w = (ui_window_e *)srv_spawn_script(this, script, 0);

	if (!w)
		return 0;
	if (!(w->type_user & 0x800)) {
		message("invalid script '%s'", script);
		srv_kill(this, w);
		return 0;
	}
	return winsert_ptr(wclass, name, flags, handler, w);
}

ui_window_e *ui_mgr_t::winsert_str(const char *wclass, const char *name, int flags, const char *handler, const char *text)
{
	ui_window_e *w = (ui_window_e *)srv_spawn_string(this, text, 0);

	if (!w)
		return 0;
	if (!(w->type_user & 0x800)) {
		message("invalid window string");
		srv_kill(this, w);
		return 0;
	}
	return winsert_ptr(wclass, name, flags, handler, w);
}

bool ui_mgr_t::wknown(ui_window_e *w)
{
	return shown.find_ptr_try(w, 0) || hidden.find_ptr_try(w, 0);
}

void ui_mgr_t::wremove(ui_window_e *w)
{
	if (wknown(w)) {
		if (w->is_visible())
			whide(w);
		vptrlist_t::node_t *node = hidden.find_ptr_try(w, 0);
		if (node)
			hidden.remove_pos(node);
		w->refs--;
		srv_kill(this, w);
	}
}

void ui_mgr_t::whide(ui_window_e *w)
{
	if (w->is_visible()) {
		shown.remove_pos(shown.find_ptr(w, 0));
		link_hidden(w);
		if (!(w->field_208 & UIW_NO_LOCK))
			unlock_keys();
		w->vf_77(0);
		if (w == focused) {
			w = 0;
			if (shown.get_count()) {
				vptrlist_t::node_t *node = shown.get_first();
				ui_window_e *next;
				do {
					next = (ui_window_e *)node->ptr;
					node = node->next;
				} while ((next->field_208 & UIW_NO_FOCUS) && node);
				if (!(next->field_208 & UIW_NO_FOCUS))
					w = next;
			}
			wfocus(w);
		}
	}
}

static inline bool is_topmost(const vptrlist_t::node_t *n)
{
	return n && (((ui_window_e *)n->ptr)->field_208 & UIW_TOPMOST);
}

void ui_mgr_t::link_shown(ui_window_e *w, bool bottom)
{
	vptrlist_t::node_t *node;

	if (!(w->field_208 & UIW_BOTTOMMOST) && !bottom) {
		bool focus = true;
		node = shown.get_first();
		while (is_topmost(node)) {
			focus &= (((ui_window_e *)node->ptr)->field_208 & UIW_NO_FOCUS) != 0;
			node = node->next;
		}
		if (node)
			shown.insert(node, w);
		else
			shown.append(w);
		if (focus && !(w->field_208 & UIW_NO_FOCUS))
			wfocus(w);
	} else {
		for (node = shown.get_last(); node; node = node->prev) {
			if (!(((ui_window_e *)node->ptr)->field_208 & UIW_BOTTOMMOST)) {
				shown.append(node, w);
				return;
			}
		}
		shown.insert(w);
	}
}

void ui_mgr_t::link_hidden(ui_window_e *w)
{
	hidden.insert(w);
}

void ui_mgr_t::wfocus(ui_window_e *w)
{
	if (focused != w) {
		if (focused) {
			focused->set_selected_view(0);
			focused->vf_80(focused, UIN_UNFOCUS, 0, 0);
		}
		focused = w;
		if (w)
			w->vf_80(w, UIN_FOCUS, 0, 0);
	}
}

void ui_mgr_t::wshow(ui_window_e *w, bool bottom)
{
	if (!w->is_visible()) {
		if (w->wclass) {
			ui_window_e *old;
			while ((old = wget(w->wclass, 0, true)) != 0) {
				if (old->is_visible())
					whide(old);
			}
		}
		hidden.remove_pos(hidden.find_ptr(w, 0));
		link_shown(w, bottom);
		if (!(w->field_208 & UIW_NO_LOCK))
			lock_keys();
		ui_event_t ev;
		ev.type = UIE_POINTER;
		ev.pointer.button = 0;
		ev.pointer.down = false;
		inp_cursor_info(&ev.pointer.x, &ev.pointer.y);
		w->set_active(true);
		w->vf_78(&ev);
		w->vf_77(1);
	}
}

void ui_mgr_t::worder(ui_window_e *w, bool bottom)
{
	if (w->is_visible()) {
		shown.remove_pos(shown.find_ptr(w, 0));
		link_shown(w, bottom);
		ui_event_t ev;
		ev.type = UIE_POINTER;
		ev.pointer.button = 0;
		ev.pointer.down = false;
		inp_cursor_info(&ev.pointer.x, &ev.pointer.y);
		w->vf_78(&ev);
	}
}

ui_window_e *ui_mgr_t::wget(const char *wclass, const char *name, bool shown_only)
{
	vptrlist_t::node_t *node;

	if (!shown_only) {
		for (node = hidden.get_first(); node; node = node->next) {
			ui_window_e *w = (ui_window_e *)node->ptr;
			if ((!wclass || !stricmp(wclass, w->wclass)) && (!name || !stricmp(name, w->name)))
				return w;
		}
	}
	for (node = shown.get_first(); node; node = node->next) {
		ui_window_e *w = (ui_window_e *)node->ptr;
		if ((!wclass || !stricmp(wclass, w->wclass)) && (!name || !stricmp(name, w->name)))
			return w;
	}
	return 0;
}

ui_window_e *ui_mgr_t::search_list(vptrlist_t *list, ui_search_t *q, ui_window_e **found, int count)
{
	for (vptrlist_t::node_t *node = list->get_first(); node; node = node->next) {
		ui_window_e *w = (ui_window_e *)node->ptr;
		if (q->by_visible && w->is_visible() != q->visible)
			continue;
		if (q->by_active && w->is_active() != q->active)
			continue;
		if (q->by_name && stricmp(w->name, q->name))
			continue;
		if (q->by_wclass && stricmp(w->wclass, q->wclass))
			continue;
		if (q->by_name_start && strstr(w->name, q->name_start) != w->name)
			continue;
		if (q->by_wclass_start && strstr(w->wclass, q->wclass_start) != w->wclass)
			continue;
		int i;
		for (i = 0; i < count; i++) {
			if (w == found[i])
				break;
		}
		if (i == count)
			return w;
	}
	return 0;
}

ui_window_e *ui_mgr_t::wsearch(const char *query, ui_window_e **found, int count)
{
	arg_t args;
	arg_t pair;
	ui_search_t q;

	q.by_visible = false;
	q.by_active = false;
	q.by_name = false;
	q.by_wclass = false;
	q.by_name_start = false;
	q.by_wclass_start = false;
	args.separate(query, '?', -1, true, false);
	while (args.argc--) {
		pair.separate(args.argv[args.argc], '=', -1, true, false);
		switch (pair.argv[0][0]) {
		case 'v':
			q.by_visible = true;
			q.visible = v_atoi(pair.argv[1]) != 0;
			break;
		case 'a':
			q.by_active = true;
			q.active = v_atoi(pair.argv[1]) != 0;
			break;
		case 'n':
			q.by_name = true;
			v_strncpy0(q.name, pair.argv[1], sizeof(q.name));
			break;
		case 'c':
			q.by_wclass = true;
			v_strncpy0(q.wclass, pair.argv[1], sizeof(q.wclass));
			break;
		case 'N':
			q.by_name_start = true;
			v_strncpy0(q.name_start, pair.argv[1], sizeof(q.name_start));
			break;
		case 'C':
			q.by_wclass_start = true;
			v_strncpy0(q.wclass_start, pair.argv[1], sizeof(q.wclass_start));
			break;
		}
	}
	ui_window_e *w = 0;
	if (!q.by_visible || q.visible)
		w = search_list(&shown, &q, found, count);
	if (!w && (!q.by_visible || q.visible != true))
		w = search_list(&hidden, &q, found, count);
	return w;
}

void ui_mgr_t::lock_keys()
{
	if (!key_locks)
		inp_set_game_keys(false);
	key_locks++;
}

void ui_mgr_t::unlock_keys()
{
	if (key_locks && --key_locks == 0)
		inp_set_game_keys(true);
}

ui_event_t *ui_mgr_t::put_event()
{
	ui_event_t *ev = &events[event_write];

	event_write = (event_write + 1) & (EVENTS - 1);
	ev->type = UIE_NONE;
	return ev;
}

ui_event_t *ui_mgr_t::get_event()
{
	if (event_read == event_write)
		return 0;
	ui_event_t *ev = &events[event_read];
	event_read = (event_read + 1) & (EVENTS - 1);
	return ev;
}

void ui_mgr_t::set_splash(ui_window_e *w)
{
	splash = w;
}

void ui_mgr_t::special(const char *cmd, const char *)
{
	if (!stricmp(cmd, "!ls")) {
		message("- name --------------- class ------------- state - flags - handler name ");
		print_list(&shown);
		print_list(&hidden);
	}
}

void ui_mgr_t::print_list(vptrlist_t *list)
{
	for (vptrlist_t::node_t *node = list->get_first(); node; node = node->next) {
		ui_window_e *w = (ui_window_e *)node->ptr;
		message(" %-21s%-20s  %-1c%-1c     %-1s%-1s%-1s%-1s%-1s%-1s  %-15s",
			w->name, w->wclass, w->is_active() ? 'A' : 'a', w->is_visible() ? 'V' : 'v',
			w->field_208 & UIW_MODAL ? "m" : ".", w->field_208 & UIW_VIEW ? "v" : ".", w->field_208 & UIW_NO_LOCK ? "l" : ".",
			w->field_208 & UIW_TOPMOST ? "t" : w->field_208 & UIW_BOTTOMMOST ? "b" : ".",
			w->field_208 & UIW_NO_FOCUS ? "f" : ".", w->field_208 & UIW_KEY_WATCHER ? "k" : ".",
			w->handler_entity ? w->handler_entity->get_classname() : "[no handler]");
	}
}
