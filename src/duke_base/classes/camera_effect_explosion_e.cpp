// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/camera_effect_explosion_e.h"
#include "game/gen/game_module_t.h"

const char *classname_camera_effect_explosion = "camera_effect_explosion";

camera_effect_explosion_e::camera_effect_explosion_e()
{
	field_170 = 0;
	field_17c = 0;
	field_185 = false;
	field_184 = false;
	field_16c = 0;
	field_174 = 0.2f;
	field_178 = 1.5f;
	field_168 = 1.0f;
}

camera_effect_explosion_e::~camera_effect_explosion_e()
{
}

void camera_effect_explosion_e::vf_64()
{
	class_1402d0::vf_64();
	field_184 = true;
	field_17c = 0;
	field_170 = 0;
}
