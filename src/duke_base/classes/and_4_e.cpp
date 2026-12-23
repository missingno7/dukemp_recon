// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/and_4_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const char *const enum_signal_type[] = { "True & False", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static const int def_signal_type = 0;

evalue_def_t and_4_e::evd_signal_type = { &entity_t::evd_run_visible, "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(and_4_e, signal_type), -1, -1, 0, ME_INT, (void *)enum_signal_type };

and_4_e::and_4_e()
{
	regp(&input1, "input1");
	regp(&input2, "input2");
	regp(&input3, "input3");
	regp(&input4, "input4");
	regp(&output, "output");
	output.assign(PA_output);
	signal_type = 0;
}

and_4_e::~and_4_e()
{
}

const char *and_4_e::get_classname()
{
	return "and_4";
}

void and_4_e::handler()
{
	if (input1.changed || input2.changed || input3.changed || input4.changed) {
		int v1 = input1.value && input2.value && input3.value && input4.value;
		if (!signal_type || (signal_type == 1 && v1) || (signal_type == 2 && !v1)) {
			output.send(sid, uid, v1);
		}
		input1.reset();
		input2.reset();
		input3.reset();
		input4.reset();
	}
}

void and_4_e::store_user_state(void *a1)
{
	char v1 = input1.value;
	vfs_write(a1, &v1, 1);
	v1 = input2.value;
	vfs_write(a1, &v1, 1);
	v1 = input3.value;
	vfs_write(a1, &v1, 1);
	v1 = input4.value;
	vfs_write(a1, &v1, 1);
	v1 = output.value;
	vfs_write(a1, &v1, 1);
}

void and_4_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	input1.value = v1;
	vfs_read(a1, &v1, 1);
	input2.value = v1;
	vfs_read(a1, &v1, 1);
	input3.value = v1;
	vfs_read(a1, &v1, 1);
	input4.value = v1;
	vfs_read(a1, &v1, 1);
	output.value = v1;
}

void and_4_e::system()
{
	entity_t::system();
}
