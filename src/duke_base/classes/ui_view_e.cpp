// Names: see the header.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "game/ui_event.h"
#include "game/gen/ui_view_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <math.h>
#include <string.h>
#include "p3/if_rend.h"
#include "p3/p3_system.h"
#include "game/gen/ui_window_e.h"

static const int def_id = -1;
static const bool def_dynamic_csystem = false;
static const int def_tab = -1;
static rect_t def_coords(0.0f, 128.0f, 0.0f, 32.0f);
static rect_t default_csystem(0.0f, 1024.0f, 0.0f, 768.0f);
static rect_t default_area(-1.0f, -2.0f, -3.0f, -4.0f);

evalue_def_t ui_view_e::evd_coords = { &entity_t::evd_run_visible, "coords", 0, &def_coords, ET_RECT, 0x0, 16, -1, offsetof(ui_view_e, coords), offsetof(ui_view_e, coords_flags), -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_area = { &ui_view_e::evd_coords, "area", 0, &default_area, ET_RECT, 0x0, 16, -1, offsetof(ui_view_e, area), offsetof(ui_view_e, area_flags), -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_csystem = { &ui_view_e::evd_area, "csystem", 0, &default_csystem, ET_RECT, 0x0, 16, -1, offsetof(ui_view_e, csystem), offsetof(ui_view_e, csystem_flags), -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_tooltip = { &ui_view_e::evd_csystem, "tooltip", 0, "", ET_STRING, 0x0, 128, -1, offsetof(ui_view_e, tooltip), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_view_e::evd_id = { &ui_view_e::evd_tooltip, "id", 0, &def_id, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_view_e, id), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_view_e::evd_dynamic_csystem = { &ui_view_e::evd_id, "dynamic_csystem", 0, &def_dynamic_csystem, ET_BOOL, 0x0, 1, -1, offsetof(ui_view_e, dynamic_csystem), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t ui_view_e::evd_tab = { &ui_view_e::evd_dynamic_csystem, "tab", 0, &def_tab, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_view_e, tab), offsetof(ui_view_e, tab_flags), -1, 0, ME_INT, 0 };

ui_view_e::ui_view_e()
{
	coords = def_coords;
	csystem = default_csystem;
	area = default_area;
	csystem_flags = 0;
	coords_flags = 0;
	area_flags = 0;
	tab_flags = 0;
	tooltip[0] = 0;
	dynamic_csystem = def_dynamic_csystem;
	area_set = true;
	enabled = true;
	visible = true;
	mouse_inside = false;
	mouse_entered = false;
	mouse_left = false;
	id = def_id;
	tab = def_tab;
	mouse_x = 0;
	mouse_y = 0;
	mouse_buttons = 0;
	selected = false;
	append = false;
	window = 0;
	type_user = 1;
	select_mode = 1;
	screen_area.set(-1.0f, 1.0f, -1.0f, 1.0f);
}

evalue_def_t *ui_view_e::get_evalue_root()
{
	return &evd_tab;
}

const char *ui_view_e::get_classname()
{
	return "ui_view";
}

ui_view_e::~ui_view_e()
{
}

void ui_view_e::init()
{
	if (!evd_area.diff_orig(this, &evd_area, 0)) {
		area = coords;
		area_set = false;
	}
	update_screen();
}

void ui_view_e::vf_71()
{
	area_set = false;
	update_screen();
}

// Outline of the view; only for windows with field_20c.
void ui_view_e::vf_70()
{
	if (window && window->field_20c) {
		unsigned long color = type_user & 0x100 ? 0xff505000 : 0xff505050;
		rect_t r;
		vec3_t line[5];
		rend_set_projection_type((projection_mode_t)2);
		get_screen_coords(&r);
		line[0].set(r.l, r.b, 0.0f);
		line[1].set(r.l, r.t, 0.0f);
		line[2].set(r.r, r.t, 0.0f);
		line[3].set(r.r, r.b, 0.0f);
		line[4] = line[0];
		rend_line_strip(color, line, 5);
	}
}

void ui_view_e::get_screen_coords(rect_t *rect)
{
	if (owner) {
		((ui_view_e *)owner)->get_screen_coords(rect);
		rect_t r = coords;
		to_screen(&r);
		r.l += 1.0f;
	r.l += rect->l;
	r.r += 1.0f;
	r.r += rect->l;
	r.t -= 1.0f - rect->t;
	r.b -= 1.0f - rect->t;
		*rect = r;
	} else {
		*rect = coords;
		to_screen(rect);
	}
}

void ui_view_e::get_screen_area(rect_t *rect)
{
	rect_t r;
	get_screen_coords(&r);
	rect->l = from_x(area.l - coords.l) + r.l;
	rect->r = from_x((float)fabs(area.l - area.r)) + rect->l;
	rect->b = r.b - from_y(coords.b - area.b);
	rect->t = rect->b - from_y((float)fabs(area.b - area.t));
}

void ui_view_e::get_coords(rect_t *rect)
{
	get_screen_coords(rect);
	to_csystem(rect);
}

// From -1 to 1 to the units of the view.
void ui_view_e::to_csystem(rect_t *rect)
{
	float w = csystem.r - csystem.l;
	float h = csystem.b - csystem.t;
	rect->l = (rect->l + 1.0f) * w * 0.5f + csystem.l;
	rect->r = (rect->r + 1.0f) * w * 0.5f + csystem.l;
	rect->t = (1.0f - rect->t) * h * 0.5f + csystem.t;
	rect->b = (1.0f - rect->b) * h * 0.5f + csystem.t;
}

void ui_view_e::to_screen(rect_t *rect)
{
	float w = csystem.r - csystem.l;
	float h = csystem.b - csystem.t;
	rect->l = (rect->l - csystem.l) / w * 2.0f - 1.0f;
	rect->r = (rect->r - csystem.l) / w * 2.0f - 1.0f;
	rect->t = 1.0f - (rect->t - csystem.t) / h * 2.0f;
	rect->b = 1.0f - (rect->b - csystem.t) / h * 2.0f;
}

void ui_view_e::get_moved_coords(rect_t *rect, float x, float y)
{
	*rect = screen_coords;
	to_csystem(rect);
	rect->offset(x, y);
	to_screen(rect);
}

bool ui_view_e::is_enabled() const
{
	return enabled;
}

bool ui_view_e::is_visible() const
{
	return visible;
}

bool ui_view_e::is_selected()
{
	return selected;
}

void ui_view_e::handler()
{
	update_screen();
	int changed = 0;
	if (coords_flags & 4) {
		changed |= 1;
		coords_flags &= ~4;
	}
	if (area_flags & 4) {
		changed |= 2;
		area_flags &= ~4;
	}
	if (changed)
		vf_83(changed);
}

bool ui_view_e::vf_72(const char *command)
{
	arg_t args;
	if (!command)
		return false;
	if (*command == '!') {
		cmd_execute(command + 1);
		return true;
	}
	args.separate(command, ' ', -1, true, false);
	if (args.argc == 3 && !stricmp(args.argv[0], name) && !stricmp(args.argv[1], "set_id")) {
		set_id(v_atoi(args.argv[2]));
		return true;
	}
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "activate")) {
		set_active(v_atoi(args.argv[2]) != 0);
		return true;
	}
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "show")) {
		vf_77(v_atoi(args.argv[2]) != 0);
		return true;
	}
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "select")) {
		set_input(v_atoi(args.argv[2]) != 0);
		return true;
	}
	return false;
}

bool ui_view_e::vf_80(ui_view_e *view, int message, void *data, void *extra)
{
	if (owner)
		return ((ui_view_e *)owner)->vf_80(view, message, data, extra);
	return false;
}

int ui_view_e::get_id()
{
	return id;
}

int ui_view_e::set_id(int new_id)
{
	int old = id;
	id = new_id;
	return old;
}

void ui_view_e::update_screen()
{
	get_screen_coords(&screen_coords);
	screen_area.l = from_x(area.l - coords.l) + screen_coords.l;
	screen_area.r = from_x((float)fabs(area.l - area.r)) + screen_area.l;
	screen_area.b = screen_coords.b - from_y(coords.b - area.b);
	screen_area.t = screen_area.b - from_y((float)fabs(area.b - area.t));
}

void ui_view_e::vf_83(int what)
{
	bool update = false;
	if ((what & 0x10) && !(what & 0xe)) {
		if (!area_set)
			area = coords;
		update = true;
	}
	if (what & 1)
		update = true;
	if (what & 2)
		update = true;
	if (what & 4) {
		update = true;
		area_set = true;
	}
	if (what & 8) {
		update = true;
		area_set = false;
		area = coords;
	}
	if ((what & 0x20) && window) {
		if (tab >= 0)
			window->add_tab(this);
		else
			window->remove_tab(this);
	}
	if (update)
		update_screen();
}

ui_view_e *ui_view_e::vf_75(const char *view_name)
{
	return !strcmp(name, view_name) ? this : 0;
}

ui_view_e *ui_view_e::vf_74(int view_id)
{
	return view_id == get_id() ? this : 0;
}

void ui_view_e::vf_79(ui_event_t *event)
{
	if (window) {
		ui_view_e *view;
		if (ui_get_ctrlcallback()(event) & 0x40)
			view = vf_81(this);
		else if (ui_get_ctrlcallback()(event) & 0x80)
			view = vf_82(this);
		else
			return;
		if (view)
			window->set_focus(view);
		event->type = UIE_NONE;
	}
}

void ui_view_e::vf_78(ui_event_t *event)
{
	if (event->type == UIE_NONE)
		return;
	if (is_selected())
		vf_79(event);
	switch (event->type) {
	case UIE_POINTER: {
		float x = event->pointer.x;
		float y = event->pointer.y;
		if (x >= screen_area.l && x <= screen_area.r && y >= screen_area.b && y <= screen_area.t) {
			bool moved = mouse_x != event->pointer.x || mouse_y != event->pointer.y;
			mouse_entered = !mouse_inside;
			mouse_inside = true;
			mouse_x = event->pointer.x;
			mouse_y = event->pointer.y;
			mouse_buttons = event->pointer.button;
			if (mouse_entered)
				vf_80(this, 0x38, 0, 0);
			if (moved)
				vf_80(this, 0x37, &mouse_x, &mouse_y);
			if (mouse_buttons) {
				if (event->pointer.down)
					vf_80(this, 0x32, &mouse_buttons, 0);
				else
					vf_80(this, 0x33, &mouse_buttons, 0);
			}
		} else {
			mouse_left = mouse_inside;
			mouse_inside = false;
			mouse_buttons = 0;
			if (mouse_left)
				vf_80(this, 0x35, 0, 0);
		}
		if (mouse_inside && !is_selected())
			set_input(true);
		else if (!mouse_inside && is_selected() && !(select_mode & 4))
			set_input(false);
		break;
	}
	case UIE_KEY:
		if (vf_80(this, event->key.down ? 10 : 11, &event->key.code, &event->key.flags))
			event->type = UIE_NONE;
		break;
	case UIE_JOY:
		if (event->joy.buttons) {
			if (vf_80(this, event->joy.down ? 0x1e : 0x1f, &event->joy.buttons, 0))
				event->type = UIE_NONE;
		} else {
			int held = ((event->joy.dir[3] << 1 | event->joy.dir[2]) << 1 | event->joy.dir[1]) << 1 | event->joy.dir[0];
			if (held && vf_80(this, 0x20, &held, 0))
				event->type = UIE_NONE;
		}
		break;
	}
}

bool ui_view_e::set_active(bool on)
{
	bool old = enabled;
	enabled = on;
	if (!on)
		set_input(false);
	return old;
}

bool ui_view_e::vf_77(bool on)
{
	bool old = visible;
	visible = on;
	set_active(on);
	if (!visible)
		set_input(false);
	return old;
}

bool ui_view_e::set_input(bool on)
{
	bool old = selected;
	selected = on;
	if (on != old) {
		if (window && (select_mode & 1)) {
			if (on)
				window->set_selected_view(this);
			else
				window->set_selected_view(0);
		}
		if (window && (select_mode & 2)) {
			if (selected)
				window->set_key_view(this);
			else if (!(select_mode & 8))
				window->set_key_view(0);
		}
		vf_80(this, !selected, 0, 0);
	}
	return old;
}

// Moves the view by a distance on the screen.
void ui_view_e::vf_73(float x, float y, bool only_area)
{
	if (!only_area)
		coords.offset(csystem_width(x), csystem_height(y));
	area.offset(csystem_width(x), csystem_height(y));
	update_screen();
	vf_83(3);
}

float ui_view_e::csystem_width(float width)
{
	return (((csystem.r - csystem.l) * width) * 0.5f);
}

float ui_view_e::csystem_height(float height)
{
	return (((csystem.b - csystem.t) * height) * -0.5f);
}

float ui_view_e::from_x(float width)
{
	return width * 2.0f / (csystem.r - csystem.l);
}

float ui_view_e::from_y(float height)
{
	return height * -2.0f / (csystem.b - csystem.t);
}

void ui_view_e::vf_76()
{
	mouse_entered = false;
	mouse_left = false;
	mouse_inside = false;
	mouse_x = 0;
	mouse_y = 0;
	mouse_buttons = 0;
}

ui_view_e *ui_view_e::vf_81(ui_view_e *view)
{
	if (owner)
		return ((ui_view_e *)owner)->vf_81(view);
	return 0;
}

ui_view_e *ui_view_e::vf_82(ui_view_e *view)
{
	if (owner)
		return ((ui_view_e *)owner)->vf_82(view);
	return 0;
}
