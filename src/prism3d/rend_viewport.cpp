// Viewport stack. File name: ours.
#include "prism3d/rend.h"

inline rect_t::rect_t(float _l, float _r, float _t, float _b)
{
	l = _l;
	r = _r;
	t = _t;
	b = _b;
}

static int depth;
static rect_t workspace;
static rect_t stack[16];
static rect_t *view;
static bool changed;

void rend_viewport(rect_t *r)
{
	depth++;
	*++view = *r;
	rend_viewport_changed();
	rend_frustum_changed();
}

void rend_viewport_pop()
{
	view--;
	depth--;
	rend_viewport_changed();
}

void rend_viewport_clear()
{
	rect_t r(-1.0f, 1.0f, 1.0f, -1.0f);

	view = stack - 1;
	depth = 0;
	rend_viewport(&r);
}

// Viewport in workspace units; returns whether it changed since the last call.
bool rend_get_viewport(rect_t *r)
{
	*r = *view;
	float width = workspace.r - workspace.l;
	float height = workspace.t - workspace.b;
	r->l = (r->l + 1.0f) * width * 0.5f + workspace.l;
	r->r = (r->r + 1.0f) * width * 0.5f + workspace.l;
	r->t = (r->t + 1.0f) * height * 0.5f + workspace.b;
	r->b = (r->b + 1.0f) * height * 0.5f + workspace.b;
	if (changed) {
		changed = false;
		return true;
	}
	return false;
}

void rend_set_workspace(rect_t *r)
{
	workspace = *r;
	rend_viewport_clear();
	rend_projection_changed();
}

void rend_get_workspace(rect_t *r)
{
	*r = workspace;
}

void rend_viewport_changed()
{
	changed = true;
}
