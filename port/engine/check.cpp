// What port/tests needs in the program: a check without a window, and a script of events and console commands. The game does not use it.
// Option -portcheck: the program has started, mounted the archives and run its scripts, and has no window. It reads the files named in
// portcheck.in through the file system of the engine and writes size and CRC-32 of each to portcheck.out; port/tests/run.py compares them.
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include "prism3d/prism3d.h"
#include "prism3d/vfs.h"
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/rend.h"
#include "prism3d/srv.h"
#include "prism3d/spawn.h"
#include "prism3d/new.h"
#include "prism3d/physics.h"
#include "prism3d/sys.h"
#include "prism3d/ui.h"
#include "p3/p3_entities.h"
#include "p3/p3_system.h"
#include "game/gen/decal_wrap_e.h"
#include "decal_file.h"
#include "port.h"

void port_touch(const port_event_t &p);  // touch.cpp
void port_touch_frame();
extern bool port_touch_draw;
void port_touch_state(char *text, int size);

static unsigned int crc32(unsigned int crc, const unsigned char *p, int n)
{
	crc = ~crc;
	while (n--) {
		crc ^= *p++;
		for (int i = 0; i < 8; i++)
			crc = crc >> 1 ^ (crc & 1 ? 0xedb88320 : 0);
	}
	return ~crc;
}

// Puts a finger on each control of port/engine/touch.cpp and writes the impulses and the key Escape that the engine then sees to touch.out
static void check_touch()
{
	static const float way[5][2] = { { -0.8f, 0 }, { 0.8f, 0 }, { 0, -0.8f }, { 0, 0.8f }, { 0.6f, -0.6f } };  // on the pad
	static const int others[] = { 2, 3, 4, 5, 6, 7, 7, 7, 8, 9, 10 };  // numbers in port_controls: jump, fire, kick, use, bomb, weapon (three times), look, go, menu
	enum { WEAPON = 7, GO = 9 };
	FILE *out = fopen("touch.out", "wb");
	port_event_t e;

	port_situation.offer = ~0;
	port_touch_frame();
	memset(&e, 0, sizeof(e));
	for (int i = 0; out && port_controls_shown && i < 5 + (int)(sizeof(others) / sizeof(others[0])); i++) {
		int n = i < 5 ? 1 : others[i - 5];
		const port_control_t c = port_controls[n];  // as it is before the touch: the pad follows the finger
		port_situation.skip = n == GO;
		e.type = PE_FINGER_DOWN;
		e.x = (int)c.x;
		e.y = (int)c.y;
		port_touch(e);
		if (i < 5) {
			e.type = PE_FINGER_MOVE;
			e.x += (int)(way[i][0] * c.r);
			e.y += (int)(way[i][1] * c.r);
			port_touch(e);
		} else if (n == WEAPON && i > 10) {  // after a tap: a short way to the left, and to the right
			e.type = PE_FINGER_MOVE;
			e.x += (int)((i == 11 ? -1.2f : 1.2f) * c.r);
			port_touch(e);
		}
		for (int up = 0; up < 2; up++) {
			inp_reset_impulses();
			inp_process();
			for (int k = 0; k < IMPULSES; k++)
				if (inp_impulse_value(k, 0) != 0.0f)
					fprintf(out, "%s ", inp_impulse_get(k)->alias);
			fprintf(out, "%s%s", inp_trigger(1)->down ? "escape" : "", inp_trigger(0x39)->down ? "space" : "");
			fprintf(out, up ? "\n" : "| ");
			e.type = PE_FINGER_UP;
			if (!up)
				port_touch(e);
		}
	}
	port_pads_open();
	port_touch_frame();
	if (out) {
		fprintf(out, "%d gamepad, controls %s\n", port_pads_count(), port_controls_shown ? "shown" : "hidden");
		fclose(out);
	}
	port_pads_close();
}

// Decals of a saved state (decal_file.h): a record of the original, one of an old version of the port, and what is written, each with its own numbers in all members and arrays
static void check_decals()
{
	enum { POINTS = 72, ARRAYS = POINTS * DECAL_POINT_BYTES, FILE_SIZE = sizeof(decal_shard_file_t) + ARRAYS, LOST = sizeof(decal_shard_t) - sizeof(decal_shard_file_t) };
	static char arrays[ARRAYS], file[FILE_SIZE], again[FILE_SIZE];
	static union { decal_shard_t shard; char bytes[sizeof(decal_shard_t) + ARRAYS]; double align; } m, old;
	const float radius = 2.5f;
	FILE *out = fopen("decals.out", "wb");
	if (!out)
		return;
	for (int i = 0; i < ARRAYS; i++)
		arrays[i] = (char)(i * 7 + 1);
	const unsigned int head[9] = { 0x01b2c3d4, 0x01b2c734, 0x01b2c974, 0x01b2ca94, 6, 12, 0x01a00000, 0x40200000, 0xcccccc01 };  // as Visual C++ leaves it: pointers, 2.5f, a byte and filling
	memcpy(file, head, sizeof(head));
	memcpy(file + sizeof(head), arrays, ARRAYS);
	#define DECAL_IS(m, count) (m.shard.point_count == 6 && m.shard.index_count == 12 && m.shard.radius == radius && m.shard.permanent && !memcmp(m.bytes + sizeof(decal_shard_t), arrays, count))
	decal_shard_from_file(&m.shard, file, POINTS);
	fprintf(out, "original %d\n", DECAL_IS(m, ARRAYS));
	decal_shard_to_file(again, &m.shard, POINTS);
	fprintf(out, "written %d\n", !memcmp(again + 16, file + 16, 8) && !memcmp(again + 28, file + 28, 5) && !memcmp(again + 36, arrays, ARRAYS));
	m.shard.points = (vec3_t *)(&m.shard + 1);
	m.shard.coords = (vec2_t *)(m.shard.points + POINTS);
	m.shard.colors = (unsigned int *)(m.shard.coords + POINTS);
	m.shard.indexes = (unsigned short *)(m.shard.colors + POINTS);
	memcpy(file, m.bytes, FILE_SIZE);
	decal_shard_from_file(&old.shard, file, POINTS);
	fprintf(out, "port 0.12 %d\n", DECAL_IS(old, ARRAYS - LOST));
	fclose(out);
}

void port_check()
{
	static unsigned char buf[65536];
	char name[512];
	FILE *in = fopen("portcheck.in", "rb"), *out = fopen("portcheck.out", "wb");

	while (in && out && fgets(name, sizeof(name), in)) {
		name[strcspn(name, "\r\n")] = 0;
		void *f = vfs_open(name, _O_RDONLY, 0);
		if (!f) {
			fprintf(out, "%s\tmissing\n", name);
			continue;
		}
		unsigned int crc = 0;
		int size = 0, n;
		while ((n = vfs_read(f, buf, sizeof(buf))) > 0) {
			crc = crc32(crc, buf, n);
			size += n;
		}
		vfs_close(f);
		fprintf(out, "%s\t%d\t%08x\n", name, size, crc);
	}
	if (in)
		fclose(in);
	if (out)
		fclose(out);
	check_touch();
	check_decals();
	message("<port> check done");
}

static char shot_name[256];

// The picture that is about to be shown, as PPM; the engine clears its buffer right after
static void shot()
{
	port_on_swap = 0;
	int w, h, bits;
	rend_get_params(&w, &h, &bits);
	rect_t r;
	r.l = r.b = 0.0f;
	r.r = (float)w;
	r.t = (float)h;
	unsigned char *buffer = (unsigned char *)malloc(w * h * 3);
	rend_get_image(buffer, &r);
	FILE *f = fopen(shot_name, "wb");
	if (f) {
		fprintf(f, "P6 %d %d 255\n", w, h);
		fwrite(buffer, 3, w * h, f);
		fclose(f);
	}
	free(buffer);
	message("<port> shot %s", shot_name);
}

static FILE *offers_file;

// One line for every change of the controls for fingers: milliseconds, and what port_touch_state says
static void offers(unsigned int time)
{
	static char last[512];
	char text[512];

	port_touch_state(text, sizeof(text));
	if (strcmp(text, last)) {
		strcpy(last, text);
		fprintf(offers_file, "%u %s\n", time, text);
		fflush(offers_file);
	}
}

static FILE *where_file;

static object_e *search_player()
{
	object_e *player = 0;
	entity_t *e;

	spawn_search("%s", "");
	while ((e = spawn_search_get()) != 0 && !player)
		if (e->get_classname() && !strcmp(e->get_classname(), "actor_player"))
			player = (object_e *)e;
	spawn_search_stop();
	return player;
}

static object_e *find_player()
{
	static object_e *player;

	if (!player)
		player = search_player();
	return player;
}

// The player is not found in every frame, so the word reach waits for one
static bool reach_wanted;

static void reach()
{
	object_e *player = find_player();
	float right, left;

	if (!player || !port_reach)
		return;
	port_reach(player->mass.r_position, &right, &left);
	message("<port> reach %.1f %.1f", right, left);
	reach_wanted = false;
}

// The word put waits for him, too; it searches each time, because a level that begins again has another one
static bool put_wanted;
static float put_place[3];

static void put()
{
	object_e *player = search_player();

	if (!player)
		return;
	player->mass.r_position = vec3_t(put_place[0], put_place[1], put_place[2]);
	player->mass.position_velocity = vec3_t(0.0f, 0.0f, 0.0f);
	player->set_transforms_dirty();
	put_wanted = false;
}

// One line for every frame: milliseconds of the game, and the place of the player
static void where()
{
	static double last;
	double time = sys_get_time();
	object_e *player;

	if (time == last)  // one more event of the same frame
		return;
	last = time;
	if ((player = find_player()) != 0)
		fprintf(where_file, "%.3f %.3f %.3f %.3f\n", time * 1000.0, player->mass.r_position[0], player->mass.r_position[1], player->mass.r_position[2]);
}

// One word of a script. Gives true when e is an event for the window
static bool script_word(char *what, port_event_t *e, port_event_t *up, unsigned int *up_time)
{
	char *arg = strchr(what, ' ');
	int word = arg ? (int)(arg++ - what) : 0;

	memset(e, 0, sizeof(*e));
	if (word == 6 && !strncmp(what, "offers", 6)) {
		offers_file = fopen(arg, "w");
		return false;
	}
	if (word == 4 && (!strncmp(what, "shot", 4) || !strncmp(what, "look", 4))) {
		v_strncpy0(shot_name, arg, sizeof(shot_name));
		port_controls_in_shot = what[0] == 'l';
		port_on_swap = shot;
		return false;
	}
	if (word == 5 && !strncmp(what, "where", 5)) {
		where_file = fopen(arg, "w");
		return false;
	}
	if (!strcmp(what, "where") && where_file) {
		fclose(where_file);
		where_file = 0;
		return false;
	}
	if (!strcmp(what, "reach")) {
		reach_wanted = true;
		return false;
	}
	if (word == 3 && !strncmp(what, "put", 3)) {
		put_wanted = sscanf(arg, "%f %f %f", &put_place[0], &put_place[1], &put_place[2]) == 3;
		return false;
	}
	if (word == 4 && !strncmp(what, "size", 4)) {
		int w = 640, h = 480;
		sscanf(arg, "%d %d", &w, &h);
		port_window_resize(w, h);
		return false;
	}
	if (word == 3 && !strncmp(what, "pad", 3)) {
		float x = 0.0f, y = 0.0f;
		int buttons = 0;
		sscanf(arg, "%f %f %d", &x, &y, &buttons);
		port_pad_test(x, y, buttons);
		return false;
	}
	bool touch = word == 5 && !strncmp(what, "touch", 5), slide = word == 5 && !strncmp(what, "slide", 5);
	if (touch || slide || (word == 4 && !strncmp(what, "lift", 4))) {
		e->type = touch ? PE_FINGER_DOWN : slide ? PE_FINGER_MOVE : PE_FINGER_UP;
		sscanf(arg, "%d %d %d", &e->code, &e->x, &e->y);
		return true;
	}
	if (!strcmp(what, "controls")) {
		port_touch_draw = true;
		return false;
	}
	if (!strcmp(what, "lost")) {
		e->type = PE_RESTORE;
		return true;
	}
	if (word == 7 && !strncmp(what, "pointer", 7)) {
		e->type = PE_POINTER;
		sscanf(arg, "%d %d", &e->x, &e->y);
		return true;
	}
	bool button = word == 6 && !strncmp(what, "button", 6), down = word == 7 && !strncmp(what, "keydown", 7), key = word == 3 && !strncmp(what, "key", 3);
	if (button || down || key || (word == 5 && !strncmp(what, "keyup", 5))) {
		e->type = button ? PE_BUTTON_DOWN : down || key ? PE_KEY_DOWN : PE_KEY_UP;
		char *rest;
		e->code = strtol(arg, &rest, 0);
		if (down || key)
			sscanf(rest, " %c", &e->text[0]);
		if (button || key) {
			*up = *e;
			up->type = button ? PE_BUTTON_UP : PE_KEY_UP;
			*up_time = port_ms() + 50;
		}
		return true;
	}
	cmd_execute(what);
	return false;
}

// The question "?ui": the windows that are shown, the front one first, and their parts: number, class, name, whether it is selected and enabled, place on
// the screen where the mouse finds it (0 to 1), text
static void say_views(ui_view_e *v, int depth)
{
	char text[512];

	if (depth && v->is_visible()) {
		text[0] = 0;
		if (v->get_evalue_def("text"))
			v->get_value("text", 0, text, sizeof(text));
		if (!text[0] && v->get_evalue_def("n_pml"))
			v->get_value("n_pml", 0, text, sizeof(text));
		for (char *p = text; *p; p++)
			if (*p == '\n' || *p == '\t')
				*p = ' ';
		rect_t r;
		v->get_screen_area(&r);
		port_say("view\t%d\t%s\t%s\t%d\t%d\t%.4f %.4f %.4f %.4f\t%s", v->id, v->get_classname(), v->name, (int)v->selected, (int)v->enabled,
			(r.l + 1.0f) / 2.0f, (1.0f - r.t) / 2.0f, (r.r + 1.0f) / 2.0f, (1.0f - r.b) / 2.0f, text);
	}
	for (entity_base_t *c = v->child_list; c; c = c->next_in_context)
		if (strcmp(((entity_t *)c)->get_classname(), "ui_handler_default") && strncmp(((entity_t *)c)->get_classname(), "ui_hdl", 6))
			say_views((ui_view_e *)c, depth + 1);
}

static void say_windows()
{
	for (vptrlist_t::node_t *n = ui_mgr->shown.get_first(); n; n = ui_mgr->shown.get_next(n)) {
		ui_window_e *w = (ui_window_e *)vptrlist_t::get_ptr(n);
		port_say("window\t%s\t%s\t%s", w->wclass, w->name, w->handler_entity ? w->handler_entity->get_classname() : "");
		say_views(w, 0);
	}
}

// Environment variable DUKEMP_TALK (with DUKEMP_STEP): port/tests/play.py works the program through its standard input and output. A line is a word
// of a script without a time; step N (runs N frames and answers "."); events (what port_note got since the last time); or a question to the game,
// which begins with "?" (include/play_report.h). An answer ends with a line ".". The program stands still while it waits for a line.
static bool talk(port_event_t *e, port_event_t *up, unsigned int *up_time)
{
	static double last = -1.0;
	static int left = -1;
	char line[512];
	double time = sys_get_time();

	if (left >= 0) {
		if (time != last)
			left--;
		last = time;
		if (left > 0)
			return false;
		if (!left)
			port_say(".");
		left = -1;
	}
	while (port_talk_read(line, sizeof(line))) {
		if (!strncmp(line, "step ", 5)) {
			left = v_atoi(line + 5);
			last = time;
			return false;
		}
		if (!strcmp(line, "events")) {
			port_say_notes();
			port_say(".");
		} else if (!strcmp(line, "?ui")) {
			say_windows();
			port_say(".");
		} else if (line[0] == '?') {
			if (port_ask)
				port_ask(line + 1);
			port_say(".");
		} else if (line[0] && script_word(line, e, up, up_time))
			return true;
	}
	cmd_execute("quit");
	left = 1 << 30;
	return false;
}

// Environment variable DUKEMP_SCRIPT: a file with lines "MILLISECONDS WHAT", the time counted from the first call. WHAT is key NUMBER [CHARACTER] (down and
// up 50 ms later; numbers of port_event_t), keydown, keyup, pointer X Y, button NUMBER, touch, slide or lift FINGER X Y (pixels of
// the window), pad X Y BUTTONS, lost (as if Android had taken the GL context), controls (draws those for fingers), shot FILE.ppm,
// look FILE.ppm (with the controls), offers FILE (from now on the controls that are there, are held, and what they drive),
// where FILE (from now on the place of the player in every frame; until where alone, before the level goes), reach (how far a shot flies to both sides), put X Y Z (the player to another place), size WIDTH HEIGHT (of the window), or a command of the console.
// Called with the events of every frame; true: e is one more event.
bool port_script(port_event_t *e)
{
	static FILE *in;
	static bool started;
	static unsigned int start, next, up_time;
	static char line[512];
	static port_event_t up;
	unsigned int now = port_ms();

	if (!started) {
		started = true;
		const char *name = getenv("DUKEMP_SCRIPT");
		in = name ? fopen(name, "r") : 0;
		start = now;
	}
	if (where_file)
		where();
	if (offers_file)
		offers(now - start);
	if (reach_wanted)
		reach();
	if (put_wanted)
		put();
	if (up_time && (int)(now - up_time) >= 0) {
		*e = up;
		up_time = 0;
		return true;
	}
	if (port_talking())
		return talk(e, &up, &up_time);
	while (in && !up_time) {
		if (!line[0]) {
			if (!fgets(line, sizeof(line), in)) {
				fclose(in);
				in = 0;
				return false;
			}
			line[strcspn(line, "\r\n")] = 0;
			next = strtoul(line, 0, 10);
		}
		if (now - start < next)
			return false;
		char what[512];
		strcpy(what, line + strspn(line, "0123456789 "));
		line[0] = 0;
		if (!what[0])
			continue;
		message("<port> %d: %s", now - start, what);
		if (script_word(what, e, &up, &up_time))
			return true;
	}
	return false;
}
