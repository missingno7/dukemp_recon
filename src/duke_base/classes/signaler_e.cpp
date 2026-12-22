// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/signaler_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_signaler = "signaler";

static int def_signal_val = 1;

evalue_def_t signaler_e::evd_signal_val = { &entity_t::evd_run_visible, "signal_val", 0, &def_signal_val, ET_INT, 0x0, sizeof(int), -1, offsetof(signaler_e, signal_val), -1, -1, 0, ME_INT, 0 };

signaler_e::signaler_e()
{
	type_user |= 0x200000;
	signal.assign(PA_output);
	signal.set_type(PT_analog);
	regp(&signal, "signal");
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
	signal_val = def_signal_val;
}

signaler_e::~signaler_e()
{
}

void signaler_e::handler()
{
	if (activate.changed && activate.value) {
		activate.reset();
		signal.send(sid, uid, signal_val);
	}
}
