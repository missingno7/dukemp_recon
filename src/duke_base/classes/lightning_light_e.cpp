// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/lightning_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_delay_min = 0.5f;
static const float def_delay_max = 3.0f;
static const float def_periode_min = 20.0f;
static const float def_periode_max = 30.0f;
static const int def_flashes_min = 1;
static const int def_flashes_max = 3;
static const float def_flash_length = 0.1f;
static const bool def_start_on = true;

evalue_def_t lightning_light_e::evd_on_value = { &light_e::evd_separate_map, "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, on_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_off_value = { &lightning_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, off_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_periode_min = { &lightning_light_e::evd_off_value, "periode_min", 0, &def_periode_min, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, periode_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_periode_max = { &lightning_light_e::evd_periode_min, "periode_max", 0, &def_periode_max, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, periode_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_delay_min = { &lightning_light_e::evd_periode_max, "delay_min", 0, &def_delay_min, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, delay_min), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_delay_max = { &lightning_light_e::evd_delay_min, "delay_max", 0, &def_delay_max, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, delay_max), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_flashes_min = { &lightning_light_e::evd_delay_max, "flashes_min", 0, &def_flashes_min, ET_INT, 0x0, sizeof(int), -1, offsetof(lightning_light_e, flashes_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t lightning_light_e::evd_flashes_max = { &lightning_light_e::evd_flashes_min, "flashes_max", 0, &def_flashes_max, ET_INT, 0x0, sizeof(int), -1, offsetof(lightning_light_e, flashes_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t lightning_light_e::evd_flash_length = { &lightning_light_e::evd_flashes_max, "flash_length", 0, &def_flash_length, ET_REAL, 0x0, 4, -1, offsetof(lightning_light_e, flash_length), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lightning_light_e::evd_start_on = { &lightning_light_e::evd_flash_length, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(lightning_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

lightning_light_e::lightning_light_e()
{
	regp(&flashing, "flashing");
	flashing.assign(PA_output);
	regp(&activate, "activate");
	activate.assign(PA_input);
	on_value = def_on_value;
	off_value = def_off_value;
	delay_min = def_delay_min;
	delay_max = def_delay_max;
	periode_min = def_periode_min;
	periode_max = def_periode_max;
	flashes_min = 1;
	flashes_max = 3;
	flash_length = def_flash_length;
	field_b80 = 0;
	field_b78 = 0;
	field_b7c = 0;
	field_b84 = 0;
	start_on = true;
	mass.separate_map = 1;
}

lightning_light_e::~lightning_light_e()
{
}

void lightning_light_e::system()
{
	entity_t::system();
}

void lightning_light_e::handler()
{
	float delta = server->loc_tdelta;
	light_e::handler();
	if (!activate.value) {
		mass.scale = 0;
		if (activate.changed)
			change++;
		field_b90 = false;
		field_b80 = 0.0f;
		activate.reset();
		return;
	}
	if (field_b90 == true) {
		field_b80 += delta;
		if (field_b80 > flash_length) {
			field_b90 = false;
			field_b84 = 0.0f;
			field_b88 = (float)(((float (*)())sys_rand)()) * (float)(delay_max - delay_min) + delay_min;
			if (--field_b8c == 0)
				field_b91 = false;
		}
	}
	if (field_b91 && !field_b90) {
		field_b84 += delta;
		if (field_b84 > field_b88) {
			field_b90 = true;
			field_b80 = 0.0f;
		}
	}
	field_b78 += delta;
	while (field_b78 > field_b7c) {
		field_b78 -= field_b7c;
		field_b7c = ((float (*)())sys_rand)() * (periode_max - periode_min) + periode_min;
		float low = flashes_min;
		field_b8c = (int)(((float (*)())sys_rand)() * (flashes_max - low) + low);
		field_b90 = true;
		field_b80 = 0.0f;
		field_b91 = true;
	}
	if (field_b90) {
		mass.scale = (int)(on_value * 65535.0);
		change++;
		if (!flashing.value)
			flashing.send(sid, uid, 1);
	} else {
		mass.scale = (int)(off_value * 65535.0);
		change++;
		if (flashing.value == 1)
			flashing.send(sid, uid, 0);
	}
}

evalue_def_t *lightning_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *lightning_light_e::get_classname()
{
	return "lightning_light";
}

void lightning_light_e::init()
{
	light_e::init();
	field_b7c = ((float (*)())sys_rand)() * (delay_max - delay_min) + delay_min;
	mass.scale = (int)(off_value * 65535.0);
	field_b90 = false;
	field_b91 = false;
	activate.receive(sid, uid, start_on);
}

void lightning_light_e::store_user_state(void *file)
{
	entity_t::store_user_state(file);
	char value = activate.value;
	vfs_write(file, &value, 1);
	value = flashing.value;
	vfs_write(file, &value, 1);
	value = field_b90;
	vfs_write(file, &value, 1);
	value = field_b91;
	vfs_write(file, &value, 1);
	vfs_write(file, &field_b78, 4);
	vfs_write(file, &field_b7c, 4);
	vfs_write(file, &field_b80, 4);
	vfs_write(file, &field_b84, 4);
	vfs_write(file, &field_b88, 4);
	vfs_write(file, &field_b8c, 4);
}

void lightning_light_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	char value;
	vfs_read(file, &value, 1);
	activate.value = value;
	vfs_read(file, &value, 1);
	flashing.value = value;
	vfs_read(file, &value, 1);
	field_b90 = value != 0;
	vfs_read(file, &value, 1);
	field_b91 = value != 0;
	vfs_read(file, &field_b78, 4);
	vfs_read(file, &field_b7c, 4);
	vfs_read(file, &field_b80, 4);
	vfs_read(file, &field_b84, 4);
	vfs_read(file, &field_b88, 4);
	vfs_read(file, &field_b8c, 4);
}
