// Viewport stack. File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/rend.h"

static int depth;
static rect_t workspace;
static rect_t viewport_stack[16];
static rect_t *view;
static bool has_changed;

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

	view = viewport_stack - 1;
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
	if (has_changed) {
		has_changed = false;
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
	has_changed = true;
}
