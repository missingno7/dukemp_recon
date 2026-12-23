// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/waves_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_start_on = true;
static const bool def_wave_out = true;
static const float def_wave_size_x = 64.0f;
static const float def_wave_size_y = 64.0f;
static const float def_speed = 0.3f;
static const float def_min = 0.6f;
static const float def_max = 1.0f;

evalue_def_t waves_light_e::evd_speed = { &light_e::evd_separate_map, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_start_on = { &waves_light_e::evd_speed, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(waves_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t waves_light_e::evd_wave_size_x = { &waves_light_e::evd_start_on, "wave_size_x", 0, &def_wave_size_x, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, wave_size_x), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_wave_size_y = { &waves_light_e::evd_wave_size_x, "wave_size_y", 0, &def_wave_size_y, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, wave_size_y), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_wave_out = { &waves_light_e::evd_wave_size_y, "wave_out", 0, &def_wave_out, ET_BOOL, 0x0, 1, -1, offsetof(waves_light_e, wave_out), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t waves_light_e::evd_min = { &waves_light_e::evd_wave_out, "min", 0, &def_min, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_max = { &waves_light_e::evd_min, "max", 0, &def_max, ET_REAL, 0x0, 4, -1, offsetof(waves_light_e, max), -1, -1, 0, ME_REAL, 0 };

void waves_light_e::system()
{
	entity_t::system();
}

waves_light_e::waves_light_e()
{
	speed = def_speed;
	mass.separate_map = 1;
	wave_size_x = def_wave_size_x;
	wave_size_y = def_wave_size_x;
	wave_out = true;
	min = def_min;
	max = def_max;
	start_on = true;
	regp(&activate, "activate");
	activate.assign(PA_input);
	field_a80 = 0.0f;
}

waves_light_e::~waves_light_e()
{
}

void waves_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
	vfs_write(a1, &field_a80, 4);
}

void waves_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
	vfs_read(a1, &field_a80, 4);
}

static inline float clamp_level(float level)
{
	if (level < 0.0f)
		level = 0.0f;
	else if (level > 1.0f)
		level = 1.0f;
	return level;
}

void waves_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
	min = clamp_level(min);
	max = clamp_level(max);
	if (max < min)
		max = min;
}

void waves_light_e::handler()
{
	float delta = server->loc_tdelta;
	light_e::handler();
	if (activate.value) {
		change++;
		if (wave_out)
			field_a80 -= delta * speed;
		else
			field_a80 += delta * speed;
	}
}
