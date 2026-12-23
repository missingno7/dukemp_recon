// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/command_e.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_command = "command";


evalue_def_t command_e::evd_command = { &object_e::evd_useable, "command", 0, "", ET_STRING, 0x0, 4, -1, offsetof(command_e, command), -1, -1, 0, ME_DSTRING, 0 };

command_e::command_e()
{
	type |= 0x200000;
	execute.assign(PA_input);
	execute.set_type(PT_logical);
	regp(&execute, "execute");
}

command_e::~command_e()
{
}

void command_e::c_handler()
{
	if (execute.changed) {
		execute.reset();
		if (execute.value) {
			cmd_execute(command.get_text());
		}
	}
}
