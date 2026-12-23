// ui_fade_image: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_FADE_IMAGE_E_H
#define GAME_UI_FADE_IMAGE_E_H
#include "game/gen/ui_fade_text_e.h"

class ui_fade_image_e : public ui_fade_text_e {	// size 0x388
public:
	ui_fade_image_e();
	virtual ~ui_fade_image_e();
	virtual void vf_84(unsigned char alpha);
};

#endif
