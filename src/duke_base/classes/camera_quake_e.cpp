// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/camera_quake_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdlib.h>
#include <math.h>

const char *classname_camera_quake = "camera_quake";

static int def_intensity = 50;
static float def_ramp_time = 1.0f;

evalue_def_t camera_quake_e::evd_intensity = { class_1402d0::last_evalue_def(), "intensity", 0, &def_intensity, ET_INT, 0x0, sizeof(int), -1, offsetof(camera_quake_e, intensity), -1, -1, 0, ME_INT, 0 };
evalue_def_t camera_quake_e::evd_ramp_time = { &camera_quake_e::evd_intensity, "ramp_time", 0, &def_ramp_time, ET_REAL, 0x0, 4, -1, offsetof(camera_quake_e, ramp_time), -1, -1, 0, ME_REAL, 0 };

camera_quake_e::camera_quake_e()
{
	intensity = def_intensity;
	ramp_time = def_ramp_time;
	level = 0;
	start_time = 0.0f;
}

camera_quake_e::~camera_quake_e()
{
}

void camera_quake_e::handler()
{
	float now = server->loc_time;
	if (active.changed && active.value)
		vf_64();
	else if (active.changed && !active.value)
		start_time = now;
	active.changed = 0;
	if (!active.value && level <= 0)
		vf_65();
	if (level == 0) {
		shake_offset.set(0.0f, 0.0f, 0.0f);
		shake_rotation.set(0.0f, 0.0f, 0.0f);
	} else {
		float speed = intensity * 0.5f;
		shake_offset[1] = (float)fmod((now - start_time) * speed * 2.0f, level * 0.125);
		shake_rotation[1] = (float)sin((now - start_time) * speed) * level * 0.0125;
		shake_rotation[0] = rand() % 2 ? shake_rotation[1] * 0.5f : shake_rotation[1] * -0.5f;
	}
	if (active.value && level < intensity)
		level = (int)((now - start_time) / ramp_time) * intensity;
	else if (!active.value && level > 0)
		level = intensity - (int)((now - start_time) / ramp_time * intensity);
}

void camera_quake_e::vf_64()
{
	class_1402d0::vf_64();
	level = 0;
	start_time = server->loc_time;
}
