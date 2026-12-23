// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_fade_image_e.h"
#include "game/gen/game_module_t.h"

ui_fade_image_e::ui_fade_image_e()
{
}

ui_fade_image_e::~ui_fade_image_e()
{
}

void ui_fade_image_e::vf_84(unsigned char a1)
{
	char v1[256];
	sprintf((char *)v1, "<IMG SRC=%s COLOR=%X%s XSCALE=STRETCH YSCALE=STRETCH>", fade_text, a1, color);
	text.set((const char *)v1);
	vf_83(1);
}
