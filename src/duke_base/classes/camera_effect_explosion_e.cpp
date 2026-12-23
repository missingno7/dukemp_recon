// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/camera_effect_explosion_e.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include <math.h>

const char *classname_camera_effect_explosion = "camera_effect_explosion";

camera_effect_explosion_e::camera_effect_explosion_e()
{
	state = 0;
	elapsed = 0.0f;
	finished = false;
	started = false;
	next_push = 0.0f;
	hold_time = 0.2f;
	fade_time = 1.5f;
	strength = 1.0f;
}

camera_effect_explosion_e::~camera_effect_explosion_e()
{
}

void camera_effect_explosion_e::handler()
{
	float fade = 0.0f;
	if (finished == true || !started)
		return;
	float t = server->loc_tdelta;
	float now = server->loc_time;
	switch (state) {
	case 0:
		if (elapsed >= hold_time) {
			state = 1;
			elapsed = 0.0f;
		}
		break;
	case 1:
		if (elapsed >= fade_time) {
			finished = true;
			state = 2;
			elapsed = 0.0f;
			vf_65();
			if (!replicated)
				srv_kill(server, this);
		}
		break;
	}
	t += elapsed;
	elapsed = t;
	float shake = (float)sin(server->loc_time * 50.0) * strength;
	switch (state) {
	case 0:
		fade = 1.0f;
		break;
	case 1:
		fade = 1.0f - (float)sin(t / fade_time * 1.57);
		break;
	}
	if (now > next_push) {
		vec3_t direction;
		direction = vec3_t(0.0f, 0.0f, 1.0f);
		direction.rotate_yaw((float)(rand() % 360));
		float z = direction[2] * strength;
		z *= fade;
		z *= 5000.0f;
		float x = direction[0] * strength;
		x *= fade;
		x *= 5000.0f;
		game_module->sub_e89a0(x, z, 0.05f);
		next_push = now + 0.05f;
	}
	shake_rotation[1] = shake * fade;
	if (rand() % 2)
		shake_rotation[0] = shake_rotation[1] * 0.5f;
	else
		shake_rotation[0] = shake_rotation[1] * -0.5f;
}

void camera_effect_explosion_e::vf_64()
{
	class_1402d0::vf_64();
	started = true;
	elapsed = 0.0f;
	state = 0;
}
