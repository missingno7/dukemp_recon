// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/and_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const char *const enum_signal_type[] = { "True & False", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static const int def_signal_type = 0;

evalue_def_t and_e::evd_signal_type = { &entity_t::evd_run_visible, "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(and_e, signal_type), -1, -1, 0, ME_INT, (void *)enum_signal_type };

and_e::and_e()
{
	regp(&input1, "input1");
	regp(&input2, "input2");
	regp(&output, "output");
	output.assign(PA_output);
	signal_type = 0;
}

and_e::~and_e()
{
}

const char *and_e::get_classname()
{
	return "and";
}

void and_e::handler()
{
	if (input1.changed || input2.changed) {
		int result = input1.value && input2.value;
		if (!signal_type || (signal_type == 1 && result) || (signal_type == 2 && !result)) {
			output.send(sid, uid, result);
		}
		input1.reset();
		input2.reset();
	}
}

void and_e::store_user_state(void *file)
{
	char value = input1.value;
	vfs_write(file, &value, 1);
	value = input2.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
}

void and_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	input1.value = value;
	vfs_read(file, &value, 1);
	input2.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
}

void and_e::system()
{
	entity_t::system();
}
