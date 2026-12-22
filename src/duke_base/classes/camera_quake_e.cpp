// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/camera_quake_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_camera_quake = "camera_quake";

static int def_intensity = 50;
static float def_ramp_time = 1.0f;

evalue_def_t camera_quake_e::evd_intensity = { class_1402d0::last_evalue_def(), "intensity", 0, &def_intensity, ET_INT, 0x0, sizeof(int), -1, offsetof(camera_quake_e, intensity), -1, -1, 0, ME_INT, 0 };
evalue_def_t camera_quake_e::evd_ramp_time = { &camera_quake_e::evd_intensity, "ramp_time", 0, &def_ramp_time, ET_REAL, 0x0, 4, -1, offsetof(camera_quake_e, ramp_time), -1, -1, 0, ME_REAL, 0 };

camera_quake_e::camera_quake_e()
{
	intensity = def_intensity;
	ramp_time = def_ramp_time;
	field_174 = 0;
	field_170 = 0.0f;
}

camera_quake_e::~camera_quake_e()
{
}

void camera_quake_e::vf_64()
{
	class_1402d0::vf_64();
	field_174 = 0;
	field_170 = server->loc_time;
}
