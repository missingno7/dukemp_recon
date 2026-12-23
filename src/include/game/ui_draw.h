// Markup drawing shared by the ui views; names ours.
#ifndef GAME_UI_DRAW_H
#define GAME_UI_DRAW_H
#include "game/gen/ui_view_e.h"
#include "game/api.h"
#include "p3/if_rend.h"
#include <math.h>
#include <stdlib.h>

// reference size of the markup: the screen for a dynamic coordinate system
inline void ui_set_pml_ref(ui_view_e *view)
{
	if (view->dynamic_csystem) {
		int width, height, bpp;
		rend_get_params(&width, &height, &bpp);
		pml_set_ref((float)width, (float)height);
	} else {
		pml_set_ref((float)fabs(view->csystem.r - view->csystem.l), (float)fabs(view->csystem.t - view->csystem.b));
	}
}

// bounding rectangle of both, y up; the name is rect_t's, the body ours
inline void rect_t::unite(rect_t *other)
{
	l = __min(l, other->l);
	b = __min(b, other->b);
	r = __max(r, other->r);
	t = __max(t, other->t);
}

inline float rect_t::width(void) const
{
	return (float)fabs(l - r);
}

inline float rect_t::height(void) const
{
	return (float)fabs(b - t);
}

#endif
