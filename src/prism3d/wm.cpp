// Game windows: which object is seen and controlled through which window (0x23dc0-0x24142). File name: ours.
#include <string.h>
#include "prism3d/cmd.h"
#include "prism3d/spawn.h"
#include "p3/p3_entity.h"

struct gwindow_t {  // object behind the platform window; only one member known
	void *unk_0;
	char unk_4[0x80];
	int state;
};

class window_t {  // size 0x18
public:
	bool open;
	gwindow_t *window;     // 0x4
	object_e *object;      // 0x8
	object_e *alt_object;  // 0xc
	object_e *input;       // 0x10
	int profile;           // 0x14

	window_t();
	void clear();
	void release(object_e *e);
	void set_object(object_e *e) { if (object) object->refs--; object = e; if (object) object->refs++; }
	void set_alt_object(object_e *e) { if (alt_object) alt_object->refs--; alt_object = e; if (alt_object) alt_object->refs++; }
	void set_input(object_e *e) { if (input) input->refs--; input = e; if (input) input->refs++; }
};

#define WINDOWS 8

static void wm_f();

static cmd_t wm_cmd = { "wm", wm_f };
// Interface of client.dll (vexgen/client_if.cpp).
extern "C" {
extern void (*client_hide)(gwindow_t *w);
extern void (*client_close)(gwindow_t *w);
extern gwindow_t *(*client_create)(int, void *);
extern void (*client_show)(gwindow_t *w);
extern void (*client_render_target)(gwindow_t *w, entity_proc_t *world, const matrix_t *m, const matrix_t *i);
}

static window_t windows[WINDOWS];

window_t::window_t()
{
	clear();
}

void window_t::clear()
{
	open = false;
	object = 0;
	alt_object = 0;
	input = 0;
	window = 0;
	profile = -1;
}

// Drops the references to e, or all of them.
void window_t::release(object_e *e)
{
	if (object && (e == object || !e)) {
		object->refs--;
		object = 0;
	}
	if (alt_object && (e == alt_object || !e)) {
		alt_object->refs--;
		alt_object = 0;
	}
	if (input && (e == input || !e)) {
		input->refs--;
		input = 0;
	}
}

P3_EXPORT void wm_close(int i);

P3_EXPORT bool wm_create(int i, void *arg)
{
	window_t *w = &windows[i];

	if (w->open)
		wm_close(i);
	w->window = client_create(0, arg);
	w->open = true;
	return true;
}

P3_EXPORT void wm_close(int i)
{
	window_t *w = &windows[i];

	w->open = false;
	client_close(w->window);
	w->release(0);
}

P3_EXPORT void wm_show(int i)
{
	client_show(windows[i].window);
}

P3_EXPORT void wm_hide(int i)
{
	client_hide(windows[i].window);
}

P3_EXPORT void wm_object(int i, object_e *e)
{
	window_t *w = &windows[i];

	if (w->open)
		w->set_object(e);
}

P3_EXPORT object_e *wm_get_object(int i)
{
	window_t *w = &windows[i];

	if (w->open)
		return w->object;
	return 0;
}

P3_EXPORT void wm_alt_object(int i, object_e *e)
{
	window_t *w = &windows[i];

	if (w->open)
		w->set_alt_object(e);
}

P3_EXPORT void wm_input(int i, object_e *e)
{
	window_t *w = &windows[i];

	if (w->open) {
		w->set_input(e);
		e->c_role = NET_autonomous;
	}
}

P3_EXPORT object_e *wm_get_input(int i)
{
	window_t *w = &windows[i];

	if (w->open)
		return w->input;
	return 0;
}

P3_EXPORT void wm_profile(int i, int profile)
{
	window_t *w = &windows[i];

	if (w->open)
		w->profile = profile;
}

void wm_init()
{
	cmd_register_command(&wm_cmd);
	for (int i = 0; i < WINDOWS; i++)
		windows[i].clear();
}

void wm_process_input()
{
	for (int i = 0; i < WINDOWS; i++) {
		window_t *w = &windows[i];
		if (w->open && w->input)
			w->input->process_input(w->profile);
	}
}

P3_EXPORT void wm_draw()
{
	for (int i = 0; i < WINDOWS; i++) {
		window_t *w = &windows[i];
		if (w->open && w->window && w->window->state == 1) {
			object_e *e = w->alt_object;
			if (!e)
				e = w->object;
			if (e && !e->pending_signal) {
				matrix_t m, inv;
				e->build_camera_matrices(&m, &inv);
				client_render_target(w->window, e->server, &m, &inv);
			}
		}
	}
}

P3_EXPORT void wm_close_inst(int i, object_e *e)
{
	window_t *w = &windows[i];

	w->release(e);
	if (!w->input && !w->object)
		wm_close(i);
}

// Window n looks through an object of the game: wm <n> alt [<server> <unit>]
static void wm_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();

	if (argc < 3)
		return;
	int i = v_atoi(argv[1]);
	if (!_stricmp(argv[2], "alt")) {
		if (argc >= 5) {
			int server = v_atoi(argv[3]);
			int unit = v_atoi(argv[4]);
			spawn_search("s=%d?u=%d?t=%d", server, unit, 1);
			object_e *e = (object_e *)spawn_search_get();
			spawn_search_stop();
			wm_alt_object(i, e);
		} else
			wm_alt_object(i, 0);
	}
}
