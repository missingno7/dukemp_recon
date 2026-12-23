// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/ui_event.h"
#include "game/gen/ui_group_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "game/gen/ui_window_e.h"

static const bool def_clip = false;

evalue_def_t ui_group_e::evd_clip = { ui_view_e::last_evalue_def(), "clip", 0, &def_clip, ET_BOOL, 0x0, 1, -1, offsetof(ui_group_e, clip), -1, -1, 0, ME_BOOL, 0 };

ui_group_e::ui_group_e()
{
	coords = csystem;
	clip = false;
	select_mode = 0;
	type_user |= 0x100;
}

evalue_def_t *ui_group_e::get_evalue_root()
{
	return &evd_clip;
}

const char *ui_group_e::get_classname()
{
	return "ui_group";
}

void ui_group_e::insert(ui_view_e *view, ui_view_e *before)
{
	if (before) {
		view->next_in_context = before->next_in_context;
		if (view->next_in_context)
			view->next_in_context->prev_in_context = view;
		view->prev_in_context = before;
		before->next_in_context = view;
		view->owner = this;
	} else if (view->append && child_list) {
		entity_base_t *last = child_list;
		while (last->next_in_context)
			last = last->next_in_context;
		last->next_in_context = view;
		view->next_in_context = 0;
		view->prev_in_context = last;
		view->owner = this;
	} else {
		add_child(view);
	}
	view->window = window;
	view->vf_83(3);
	if (window)
		window->add_tab(view);
}

void ui_group_e::remove(ui_view_e *view)
{
	if (window) {
		window->remove_tab(view);
		if (window->selected_view)
			window->set_selected_view(0);
		if (window->key_view)
			window->set_key_view(0);
		if (window->mouse_view)
			window->clear_mouse_view();
	}
	remove_child(view);
}

bool ui_group_e::move(ui_view_e *view, bool back)
{
	entity_base_t *other, *before, *after;
	if (!back) {
		other = view->next_in_context;
		if (other) {
			before = view->prev_in_context;
			after = other->next_in_context;
			other->prev_in_context = before;
			other->next_in_context = view;
			if (before)
				before->next_in_context = other;
			else
				child_list = other;
			view->prev_in_context = other;
			view->next_in_context = after;
			if (after)
				after->prev_in_context = view;
		} else
			return false;
	} else {
		before = view->prev_in_context;
		if (before) {
			other = before->prev_in_context;
			before->next_in_context = view->next_in_context;
			before->prev_in_context = view;
			after = before->next_in_context;
			if (other)
				other->next_in_context = view;
			else
				child_list = view;
			view->next_in_context = before;
			view->prev_in_context = other;
			if (after)
				after->prev_in_context = before;
		} else
			return false;
	}
	return true;
}

void ui_group_e::vf_70()
{
	ui_view_e::vf_70();
	if (is_visible()) {
		ui_view_e::vf_70();
		ui_view_e *last = get_last_child();
		ui_view_e *view = last;
		if (clip)
			pml_scissor(&screen_coords);
		if (last) {
			do {
				view->vf_70();
				view = get_prev_child(view);
			} while (view != last);
		}
		if (clip)
			pml_scissor_pop();
	}
}

bool ui_group_e::vf_72(const char *command)
{
	bool done = ui_view_e::vf_72(command);
	for (ui_view_e *view = (ui_view_e *)child_list; !done && view; view = (ui_view_e *)view->next_in_context)
		done = view->vf_72(command);
	return done;
}

void ui_group_e::handler()
{
	ui_view_e::handler();
	for (ui_view_e *view = (ui_view_e *)child_list; view; view = (ui_view_e *)view->next_in_context)
		view->handler();
}

void ui_group_e::vf_83(int what)
{
	int child_what = what & ~0x10;
	if (child_what) {
		for (ui_view_e *view = (ui_view_e *)child_list; view; view = (ui_view_e *)view->next_in_context)
			view->vf_83(child_what);
	}
	ui_view_e::vf_83(what);
}

void ui_group_e::vf_78(ui_event_t *event)
{
	if (is_enabled()) {
		ui_view_e::vf_78(event);
		ui_view_e *last = get_last_child();
		ui_view_e *view = last;
		if (last) {
			do {
				if (view->is_enabled())
					view->vf_78(event);
				view = get_prev_child(view);
			} while (event->type != UIE_NONE && view != last);
		}
	}
}

ui_view_e *ui_group_e::get_prev_child(ui_view_e *child)
{
	if (child && child->prev_in_context)
		return (ui_view_e *)child->prev_in_context;
	return get_last_child();
}

ui_view_e *ui_group_e::get_next_child(ui_view_e *child)
{
	if (child && child->next_in_context)
		return (ui_view_e *)child->next_in_context;
	return get_first_child();
}

ui_view_e *ui_group_e::get_last_child()
{
	entity_base_t *view = child_list;
	if (!view)
		return 0;
	while (view->next_in_context)
		view = view->next_in_context;
	return (ui_view_e *)view;
}

ui_view_e *ui_group_e::get_first_child()
{
	return (ui_view_e *)child_list;
}

ui_view_e *ui_group_e::vf_75(const char *view_name)
{
	ui_view_e *found = ui_view_e::vf_75(view_name);
	if (!found) {
		ui_view_e *last = get_last_child();
		ui_view_e *view = last;
		while (view) {
			found = view->vf_75(view_name);
			if (found)
				break;
			view = get_prev_child(view);
			if (view == last)
				return 0;
		}
	}
	return found;
}

ui_view_e *ui_group_e::vf_74(int view_id)
{
	ui_view_e *found = ui_view_e::vf_74(view_id);
	if (!found) {
		ui_view_e *last = get_last_child();
		ui_view_e *view = last;
		while (view) {
			found = view->vf_74(view_id);
			if (found)
				break;
			view = get_prev_child(view);
			if (view == last)
				return 0;
		}
	}
	return found;
}

bool ui_group_e::vf_87(int a1)
{
	return true;
}
