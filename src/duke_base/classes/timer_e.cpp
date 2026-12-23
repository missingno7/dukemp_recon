// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/timer_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_start_running = false;
static const float def_period = 0.0f;
static const bool def_trigger_once = false;

evalue_def_t timer_e::evd_start_running = { &entity_t::evd_run_visible, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, offsetof(timer_e, start_running), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t timer_e::evd_period = { &timer_e::evd_start_running, "period", 0, &def_period, ET_REAL, 0x0, 4, -1, offsetof(timer_e, period), -1, -1, 0, ME_REAL, 0 };
evalue_def_t timer_e::evd_trigger_once = { &timer_e::evd_period, "trigger_once", 0, &def_trigger_once, ET_BOOL, 0x0, 1, -1, offsetof(timer_e, trigger_once), -1, -1, 0, ME_BOOL, 0 };

timer_e::timer_e()
{
	regp(&active, "active");
	regp(&signal, "signal");
	regp(&curr_time, "curr_time");
	signal.assign(PA_output);
	curr_time.assign(PA_output);
	curr_time.set_type(PT_analog);
	field_21c = 0.0f;
	start_running = false;
	period = def_period;
	trigger_once = false;
}

timer_e::~timer_e()
{
}

void timer_e::system()
{
	entity_t::system();
}

evalue_def_t *timer_e::get_evalue_root()
{
	return &evd_trigger_once;
}

const char *timer_e::get_classname()
{
	return "timer";
}

void timer_e::handler()
{
	entity_t::handler();
	if (active.changed) {
		active.reset();
		field_21c = period;
	}
	if (active.value) {
		field_21c -= (float)server->loc_tdelta;
		if (field_21c < 0.0f) {
			curr_time.send(sid, uid, 0);
			if (trigger_once)
				active.value = 0;
			else
				field_21c += period;
			signal.send(sid, uid, 1);
		} else
			curr_time.send(sid, uid, (int)field_21c);
	}
}

void timer_e::init()
{
	entity_t::init();
	if (start_running)
		active.receive(sid, uid, start_running);
}

void timer_e::store_user_state(void *file)
{
	char value = active.value;
	vfs_write(file, &value, 1);
	value = signal.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &curr_time.value, 4);
	vfs_write(file, &field_21c, 4);
}

void timer_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	active.value = value;
	vfs_read(file, &value, 1);
	signal.value = value;
	vfs_read(file, &curr_time.value, 4);
	vfs_read(file, &field_21c, 4);
}
