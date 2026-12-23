// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/ui_event.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <math.h>
#include "game/gen/ui_handler_e.h"
#include "p3/if_process.h"

static bmem_manager tab_mm;	// nodes of the lists of all windows
static bool tab_mm_ready;

evalue_def_t ui_window_e::evd_wclass = { ui_group_e::last_evalue_def(), "wclass", 0, "", ET_STRING, 0x0, 32, -1, offsetof(ui_window_e, wclass), -1, -1, 0, ME_STRING, 0 };

ui_window_e::ui_window_e()
{
	wclass[0] = 0;
	field_20d = false;
	field_208 = 0;
	handler_entity = 0;
	field_220 = 0;
	field_224 = 0;
	visible = false;
	key_view = 0;
	selected_view = 0;
	mouse_view = 0;
	type_user |= 0x800;
	field_20c = false;
	window = this;
	if (!tab_mm_ready) {
		vptrlist_t::init_mm_only(16, &tab_mm);
		tab_mm_ready = true;
	}
	tabs.init_mm(&tab_mm);
}

evalue_def_t *ui_window_e::get_evalue_root()
{
	return &evd_wclass;
}

const char *ui_window_e::get_classname()
{
	return "ui_window";
}

void ui_window_e::set_selected_view(ui_view_e *view)
{
	if (view != selected_view) {
		if (selected_view)
			selected_view->set_input(false);
		selected_view = view;
	}
}

void ui_window_e::set_key_view(ui_view_e *view)
{
	key_view = view;
}

void ui_window_e::set_mouse_view(ui_view_e *view)
{
	mouse_view = view;
}

void ui_window_e::clear_mouse_view()
{
	mouse_view = 0;
}

// Makes this the window of all views below a group.
void ui_window_e::enter_group(ui_group_e *group)
{
	ui_view_e *last = group->get_last_child();
	group->window = this;
	ui_view_e *view = last;
	if (last) {
		do {
			if (!key_view && (view->select_mode & 8))
				key_view = view;
			if (view->type_user & 0x100)
				enter_group((ui_group_e *)view);
			else
				view->window = this;
			view = group->get_prev_child(view);
		} while (view != last);
	}
}

void ui_window_e::post_init()
{
	entity_t::post_init();
	enter_group(this);
}

void ui_window_e::init()
{
	ui_view_e::init();
	collect_tabs(0);
}

void ui_window_e::sig_system()
{
	if (pending_signal == SIG_term) {
		if (handler_entity)
			set_handler(0);
		tabs.remove_all();
	}
	entity_t::sig_system();
}

void ui_window_e::vf_78(ui_event_t *event)
{
	if (event->type != UIE_KEY && event->type != UIE_JOY) {
		if (mouse_view)
			mouse_view->vf_78(event);
		else
			ui_group_e::vf_78(event);
		return;
	}
	if (event->type == UIE_KEY) {
		if (event->key.down ? vf_80(this, 10, &event->key.code, &event->key.flags) : vf_80(this, 11, &event->key.code, &event->key.flags)) {
			event->type = UIE_NONE;
			return;
		}
	} else if (event->type == UIE_JOY) {
		if (event->joy.buttons) {
			if (vf_80(this, event->joy.down ? 0x1e : 0x1f, &event->joy.buttons, 0)) {
				event->type = UIE_NONE;
				return;
			}
		} else {
			int held = ((event->joy.dir[3] << 1 | event->joy.dir[2]) << 1 | event->joy.dir[1]) << 1 | event->joy.dir[0];
			if (held && vf_80(this, 0x20, &held, 0)) {
				event->type = UIE_NONE;
				return;
			}
		}
	}
	if (key_view)
		key_view->vf_78(event);
	else if (selected_view)
		selected_view->vf_78(event);
	else if (!(field_208 & 0x20))
		vf_79(event);
}

bool ui_window_e::vf_77(bool on)
{
	bool old = ui_view_e::vf_77(on);
	if (!old) {
		if (visible)
			vf_80(this, 0x66, 0, 0);
	} else {
		if (!visible)
			vf_80(this, 0x67, 0, 0);
	}
	if (!visible && field_20d) {
		for (int i = 0; i <= ui_phigh(); i++)
			ui_pshow(i);
		field_20d = false;
	}
	return old;
}

void ui_window_e::vf_70()
{
	if (handler_entity)
		handler_entity->vf_72();
	clip = true;
	ui_group_e::vf_70();
}

bool ui_window_e::vf_80(ui_view_e *view, int message, void *data, void *extra)
{
	if (view == this) {
		if (message == 0x38 && (field_208 & 2) && !field_20d) {
			for (int i = 0; i <= ui_phigh(); i++)
				ui_phide(i);
			field_20d = true;
		} else if (message == 0x35 && (field_208 & 2) && field_20d) {
			for (int i = 0; i <= ui_phigh(); i++)
				ui_pshow(i);
			field_20d = false;
		} else {
			switch (message) {
			case 0x64:
				if (handler_entity)
					handler_entity->vf_68();
				break;
			case 0x65:
				if (handler_entity)
					handler_entity->vf_69();
				break;
			case 0x66:
				if (handler_entity)
					handler_entity->vf_70();
				break;
			case 0x67:
				if (handler_entity)
					handler_entity->vf_71();
				break;
			case 0x68:
				if (handler_entity)
					handler_entity->vf_73();
				break;
			case 0x69:
				if (handler_entity)
					handler_entity->vf_74();
				break;
			}
		}
	}
	if (handler_entity) {
		bool done = handler_entity->vf_65(view, message, data, extra);
		if (!done && view->get_id() > 0)
			return handler_entity->vf_64(view->get_id(), message, data, extra);
		return done;
	}
	return false;
}

// The handler is an entity of the process "__ui_proc", made from the text in source.
void ui_window_e::set_handler(const char *source)
{
	if (handler_entity) {
		vf_80(this, 0x65, 0, 0);
		handler_entity->set_window(0);
		handler_entity->refs--;
		srv_kill((entity_proc_t *)process_get("__ui_proc"), handler_entity);
		handler_entity = 0;
	}
	if (source) {
		handler_entity = (ui_handler_e *)srv_spawn_entity((entity_proc_t *)process_get("__ui_proc"), source, 0);
		if (handler_entity) {
			handler_entity->refs++;
			handler_entity->set_window(this);
			vf_80(this, 0x64, 0, 0);
		}
	}
}

int compare_tabs(const void *a, const void *b);

void ui_window_e::vf_88(float x, float y)
{
	ui_view_e::vf_73((x - field_220), (y - field_224), 0);
	field_220 = x;
	field_224 = y;
}

void ui_window_e::vf_73(float dx, float dy, bool a3)
{
	ui_view_e::vf_73(dx, dy, 0);
	field_220 = (dx + field_220);
	field_224 = (dy + field_224);
}

void ui_window_e::collect_tabs(ui_group_e *group)
{
	if (!group) {
		collect_tabs(this);
		tabs.sort(compare_tabs);
		return;
	}
	if (group->tab >= 0)
		tabs.append(group);
	ui_view_e *view = group->get_last_child();
	ui_view_e *last = view;
	if (view) {
		do {
			if (view->type_user & 0x100)
				collect_tabs((ui_group_e *)view);
			else if (view->tab >= 0)
				tabs.append(view);
			view = group->get_prev_child(view);
		} while (view != last);
	}
}

int compare_tabs(const void *a, const void *b)
{
	ui_view_e *view_a = (ui_view_e *)(*(vptrlist_t::node_t **)a)->ptr;
	ui_view_e *view_b = (ui_view_e *)(*(vptrlist_t::node_t **)b)->ptr;
	if (view_a->tab > view_b->tab)
		return 1;
	return view_a->tab < view_b->tab ? -1 : 0;
}

void ui_window_e::add_tab(ui_view_e *view)
{
	if (view->tab >= 0) {
		vptrlist_t::node_t *node = tabs.find_ptr_try(view, 0);
		if (!node)
			node = tabs.append(view);
		vptrlist_t::node_t *prev = node->prev;
		while (prev && compare_tabs(&prev, &node) > 0) {
			node->ptr = prev->ptr;
			prev->ptr = view;
			node = prev;
			prev = node->prev;
		}
		vptrlist_t::node_t *next = node->next;
		while (next && compare_tabs(&node, &next) > 0) {
			node->ptr = next->ptr;
			next->ptr = view;
			node = next;
			next = node->next;
		}
	}
}

void ui_window_e::remove_tab(ui_view_e *view)
{
	tabs.remove_ptr_try(view);
}

// Moves the mouse to the middle of the view.
void ui_window_e::set_focus(ui_view_e *view)
{
	if (view) {
		rect_t r;
		ui_event_t event;
		ui_wfocus(this);
		view->get_screen_area(&r);
		event.type = UIE_POINTER;
		event.pointer.x = (float)fabs(r.l - r.r) * 0.5f + r.l;
		event.pointer.y = r.t - (float)fabs(r.b - r.t) * 0.5f;
		event.pointer.button = 0;
		vf_78(&event);
	}
}

ui_view_e *ui_window_e::vf_81(ui_view_e *view)
{
	ui_view_e *found;
	vptrlist_t::node_t *node;
	if (view && (node = tabs.find_ptr_try(view, 0)) != 0) {
		found = handler_entity ? handler_entity->vf_66(view) : 0;
		if (!found) {
			bool wrapped = false;
			ui_view_e *v;
			do {
				node = node->next;
				if (!node) {
					node = tabs.get_first();
					wrapped = true;
				}
				v = (ui_view_e *)node->ptr;
				found = v->is_visible() && v->is_enabled() && (wrapped || v->tab > view->tab) ? v : 0;
			} while (!found && v != view);
		}
	} else {
		found = handler_entity ? handler_entity->vf_66(view) : 0;
		if (!found && tabs.get_count()) {
			node = tabs.get_first();
			do {
				ui_view_e *v = (ui_view_e *)node->ptr;
				found = v->is_visible() && v->is_enabled() ? v : 0;
				node = node->next;
			} while (!found && node);
		}
	}
	if (!found)
		return 0;
	if (found == view)
		found = 0;
	return found;
}

ui_view_e *ui_window_e::vf_82(ui_view_e *view)
{
	ui_view_e *found;
	vptrlist_t::node_t *node;
	if (view && (node = tabs.find_ptr_try(view, 0)) != 0) {
		found = handler_entity ? handler_entity->vf_67(view) : 0;
		if (!found) {
			bool wrapped = false;
			ui_view_e *v;
			do {
				node = node->prev;
				if (!node) {
					node = tabs.get_last();
					wrapped = true;
				}
				v = (ui_view_e *)node->ptr;
				found = v->is_visible() && v->is_enabled() && (wrapped || v->tab < view->tab) ? v : 0;
			} while (!found && v != view);
		}
	} else {
		found = handler_entity ? handler_entity->vf_67(view) : 0;
		if (!found && tabs.get_count()) {
			node = tabs.get_last();
			do {
				ui_view_e *v = (ui_view_e *)node->ptr;
				found = v->is_visible() && v->is_enabled() ? v : 0;
				node = node->prev;
			} while (!found && node);
		}
	}
	if (!found)
		return 0;
	if (found == view)
		found = 0;
	return found;
}
