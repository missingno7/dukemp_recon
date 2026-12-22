// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_camera_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_camera = "actor_camera";

void actor_camera_e::init()
{
	sub_8c2f0();
	object_e::init();
}

void actor_camera_e::vf_95()
{
	class_137000::vf_95();
}

void actor_camera_e::vf_96()
{
	class_137000::vf_96();
	sub_8cc80(field_b34);
}

void actor_camera_e::sub_8cc80(int a1)
{
	sub_8c2f0();
	sub_8d590(a1);
}

int actor_camera_e::sub_8d590(int a1)
{
	int v1 = field_b34;
	sub_8d5c0(v1);
	field_b34 = a1;
	return v1;
}

void actor_camera_e::sub_8d5c0(int a1)
{
	if (field_b34 == a1) {
		field_b34 = 0;
	}
}
