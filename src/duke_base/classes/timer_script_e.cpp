// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/timer_script_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <math.h>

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
	delays = 0;
	delay_count = 0;
	delay_index = 0;
	elapsed = 0.0f;
}

timer_script_e::~timer_script_e()
{
}

void timer_script_e::init()
{
	entity_t::init();
	on = start_on;
	active.receive(sid, uid, start_active);
	sub_b72b0();
}

void timer_script_e::sub_b72b0()
{
	char *text = (char *)_alloca(script.get_length() + 1);
	strcpy(text, script.get_text());
	delay_count = 1;
	for (int i = 0; i < (int)script.get_length(); i++)
		delay_count += text[i] == ',';
	mem_sys_free(delays);
	delays = (float *)mem_sys_alloc(delay_count * sizeof(float));
	int n = 0;
	char *token = strtok(text, ", ");
	while (token && n < delay_count) {
		delays[n++] = (float)fabs(strtod(token, 0));
		token = strtok(0, ", ");
	}
	delay_count = n;
}

void timer_script_e::destroy()
{
	entity_t::destroy();
	mem_sys_free(delays);
}

void timer_script_e::handler()
{
	if (active.value && delay_index < delay_count) {
		elapsed += (float)server->loc_tdelta;
		if (elapsed > delays[delay_index]) {
			elapsed -= delays[delay_index];
			delay_index++;
			if (!run_once && delay_index > delay_count - 1)
				delay_index = 0;
			on = !on;
			signal.send(sid, uid, on);
		}
	}
}
