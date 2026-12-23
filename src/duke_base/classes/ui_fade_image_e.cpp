// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_fade_image_e.h"
#include "game/gen/game_module_t.h"

ui_fade_image_e::ui_fade_image_e()
{
}

ui_fade_image_e::~ui_fade_image_e()
{
}

void ui_fade_image_e::vf_84(unsigned char alpha)
{
	char pml[256];
	sprintf((char *)pml, "<IMG SRC=%s COLOR=%X%s XSCALE=STRETCH YSCALE=STRETCH>", fade_text, alpha, color);
	text.set((const char *)pml);
	vf_83(1);
}
