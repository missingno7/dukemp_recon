// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/cvar_e.h"
#include "p3/p3_defs.h"
#include "p3/if_cvar.h"
#include "p3/p3_system.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdio.h>

const char *classname_cvar = "cvar";


evalue_def_t cvar_e::evd_cvar = { &object_e::evd_useable, "cvar", 0, "", ET_STRING, 0x0, 4, -1, offsetof(cvar_e, cvar), -1, -1, 0, ME_DSTRING, 0 };

cvar_e::cvar_e()
{
	type |= 0x200000;
	set_value.assign(PA_input);
	set_value.set_type(PT_analog);
	regp(&set_value, "set_value");
	get_value.assign(PA_output);
	get_value.set_type(PT_analog);
	regp(&get_value, "get_value");
	get.assign(PA_input);
	get.set_type(PT_logical);
	regp(&get, "get");
}

cvar_e::~cvar_e()
{
}

void cvar_e::c_handler()
{
	if (set_value.changed) {
		cvar_t *var = cvar_get(cvar.get_text());
		set_value.reset();
		if (var) {
			char text[256];
			sprintf(text, "%d", set_value.value);
			var->set(text);
		}
	}
	if (get.changed) {
		cvar_t *var = cvar_get(cvar.get_text());
		get.reset();
		if (var)
			get_value.send(sid, uid, v_atoi(var->value));
	}
}
