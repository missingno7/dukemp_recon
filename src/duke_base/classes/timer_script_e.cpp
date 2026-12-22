// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/timer_script_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_timer_script = "timer_script";

static bool def_start_active = true;
static bool def_start_on = false;
static bool def_run_once = false;

evalue_def_t timer_script_e::evd_script = { &entity_t::evd_run_visible, "script", 0, "", ET_STRING, 0x0, 4, -1, offsetof(timer_script_e, script), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t timer_script_e::evd_start_active = { &timer_script_e::evd_script, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(timer_script_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t timer_script_e::evd_start_on = { &timer_script_e::evd_start_active, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(timer_script_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t timer_script_e::evd_run_once = { &timer_script_e::evd_start_on, "run_once", 0, &def_run_once, ET_BOOL, 0x0, 1, -1, offsetof(timer_script_e, run_once), -1, -1, 0, ME_BOOL, 0 };

timer_script_e::timer_script_e()
{
	type_user |= 0x200000;
	signal.assign(PA_output);
	signal.set_type(PT_logical);
	regp(&signal, "signal");
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	start_on = def_start_on;
	start_active = def_start_active;
	run_once = def_run_once;
	script.set("1");
	field_1bc = 0;
	field_1c0 = 0;
	field_1c4 = 0;
	field_1c8 = 0.0f;
}

timer_script_e::~timer_script_e()
{
}
