// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/strobe_light_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_frequency = 10.0f;
static const bool def_start_on = true;

evalue_def_t strobe_light_e::evd_on_value = { &light_e::evd_separate_map, "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, offsetof(strobe_light_e, on_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t strobe_light_e::evd_off_value = { &strobe_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, offsetof(strobe_light_e, off_value), -1, -1, 0, ME_REAL, 0 };
evalue_def_t strobe_light_e::evd_frequency = { &strobe_light_e::evd_off_value, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(strobe_light_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t strobe_light_e::evd_start_on = { &strobe_light_e::evd_frequency, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(strobe_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

strobe_light_e::strobe_light_e()
{
	on_value = def_on_value;
	off_value = def_off_value;
	start_on = true;
	frequency = def_frequency;
	field_a8c = 0;
	mass.separate_map = 1;
	regp(&activate, "activate");
	activate.assign(PA_input);
}

strobe_light_e::~strobe_light_e()
{
}

void strobe_light_e::system()
{
	entity_t::system();
}
