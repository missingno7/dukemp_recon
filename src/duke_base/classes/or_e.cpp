// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/or_e.h"
#include "game/gen/game_module_t.h"

or_e::or_e()
{
	regp(&input1, "input1");
	regp(&input2, "input2");
	regp(&output, "output");
	output.assign(PA_output);
}

or_e::~or_e()
{
}

void or_e::store_user_state(void *file)
{
	char value = input1.value;
	vfs_write(file, &value, 1);
	value = input2.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
}

void or_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	input1.value = value;
	vfs_read(file, &value, 1);
	input2.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
}

void or_e::system()
{
	entity_t::system();
}

const char *or_e::get_classname()
{
	return "or";
}

void or_e::handler()
{
	if (input1.changed || input2.changed) {
		output.send(sid, uid, (input1.value || input2.value));
		input1.reset();
		input2.reset();
	}
}
