// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/counter_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_count_from = 0;
static const int def_count_to = 0;
static const float def_frequency = 0.0f;
static const bool def_repeat = false;
static const bool def_bounce = false;
static const bool def_start_active = false;

evalue_def_t counter_e::evd_count_from = { &entity_t::evd_run_visible, "count_from", 0, &def_count_from, ET_INT, 0x0, sizeof(int), -1, offsetof(counter_e, count_from), -1, -1, 0, ME_INT, 0 };
evalue_def_t counter_e::evd_count_to = { &counter_e::evd_count_from, "count_to", 0, &def_count_to, ET_INT, 0x0, sizeof(int), -1, offsetof(counter_e, count_to), -1, -1, 0, ME_INT, 0 };
evalue_def_t counter_e::evd_start_active = { &counter_e::evd_count_to, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(counter_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t counter_e::evd_frequency = { &counter_e::evd_start_active, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(counter_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t counter_e::evd_repeat = { &counter_e::evd_frequency, "repeat", 0, &def_repeat, ET_BOOL, 0x0, 1, -1, offsetof(counter_e, repeat), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t counter_e::evd_bounce = { &counter_e::evd_repeat, "bounce", 0, &def_bounce, ET_BOOL, 0x0, 1, -1, offsetof(counter_e, bounce), -1, -1, 0, ME_BOOL, 0 };

counter_e::counter_e()
{
	regp(&output, "output");
	output.assign(PA_output);
	regp(&start, "start");
	regp(&stop, "stop");
	regp(&reset, "reset");
	field_298 = 0;
	field_29c = 1;
	field_2a0 = 0;
	count_from = 0;
	count_to = 0;
	frequency = def_frequency;
	field_2a8 = 1;
	repeat = false;
	bounce = false;
	start_active = false;
	field_2a4 = 0;
}

counter_e::~counter_e()
{
}

void counter_e::system()
{
	entity_t::system();
}

evalue_def_t *counter_e::get_evalue_root()
{
	return &evd_bounce;
}

const char *counter_e::get_classname()
{
	return "counter";
}

void counter_e::init()
{
	entity_t::init();
	start.receive(sid, uid, start_active);
}

void counter_e::handler()
{
	entity_t::handler();
	if (frequency == 0.0f)
		return;
	if (start.changed) {
		if (start.value)
			field_2a4 = 1;
		start.reset();
	}
	if (stop.changed) {
		if (stop.value)
			field_2a4 = 0;
		stop.reset();
	}
	if (reset.changed) {
		if (reset.value) {
			field_29c = 1;
			field_2a8 = 1;
		}
		reset.reset();
	}
	if (!field_2a4)
		return;
	field_2a0 += (float)server->loc_tdelta;
	float step = 1.0f / frequency;
	if (field_2a0 >= step) {
		int n = 0;
		do {
			field_2a0 -= step;
			n++;
		} while (field_2a0 >= step);
		if (field_29c == 1) {
			field_29c = 0;
			field_298 = count_from;
			output.send(sid, uid, field_298);
			return;
		} else if (field_2a8) {
			if (count_to > count_from) {
				field_298 += n;
				if (field_298 > count_to) {
					if (repeat) {
						if (bounce) {
							field_298 = count_to * 2 - field_298;
							field_2a8 = 0;
						} else
							field_29c = 1;
					} else {
						field_298 = count_to;
						field_2a4 = 0;
						field_2a8 = 1;
						field_29c = 1;
					}
				}
			} else {
				field_298 -= n;
				if (field_298 < count_to) {
					if (repeat) {
						if (bounce) {
							field_298 = count_to * 2 - field_298;
							field_2a8 = 0;
						} else
							field_29c = 1;
					} else {
						field_298 = count_to;
						field_2a4 = 0;
						field_2a8 = 1;
						field_29c = 1;
					}
				}
			}
		} else {
			if (count_to > count_from) {
				field_298 -= n;
				if (field_298 < count_from) {
					if (repeat) {
						if (bounce) {
							field_298 = count_from * 2 - field_298;
							field_2a8 = 1;
						} else
							field_29c = 1;
					} else {
						field_298 = count_to;
						field_2a4 = 0;
						field_2a8 = 1;
						field_29c = 1;
					}
				}
			} else {
				field_298 += n;
				if (field_298 > count_from) {
					if (repeat) {
						if (bounce) {
							field_298 = count_from * 2 - field_298;
							field_2a8 = 1;
						} else
							field_29c = 1;
					} else {
						field_298 = count_to;
						field_2a4 = 0;
						field_2a8 = 1;
						field_29c = 1;
					}
				}
			}
		}
		output.send(sid, uid, field_298);
	}
}

void counter_e::store_user_state(void *file)
{
	char value = start.value;
	vfs_write(file, &value, 1);
	value = stop.value;
	vfs_write(file, &value, 1);
	value = reset.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &output.value, 4);
	vfs_write(file, &field_298, 4);
	vfs_write(file, &field_29c, 4);
	vfs_write(file, &field_2a0, 4);
	vfs_write(file, &field_2a4, 4);
	vfs_write(file, &field_2a8, 4);
}

void counter_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	start.value = value;
	vfs_read(file, &value, 1);
	stop.value = value;
	vfs_read(file, &value, 1);
	reset.value = value;
	vfs_read(file, &output.value, 4);
	vfs_read(file, &field_298, 4);
	vfs_read(file, &field_29c, 4);
	vfs_read(file, &field_2a0, 4);
	vfs_read(file, &field_2a4, 4);
	vfs_read(file, &field_2a8, 4);
}
