// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/not_e.h"
#include "game/gen/game_module_t.h"

not_e::not_e()
{
	regp(&input, "input");
	regp(&output, "output");
	output.assign(PA_output);
}

not_e::~not_e()
{
}

const char *not_e::get_classname()
{
	return "not";
}

void not_e::handler()
{
	if (input.changed) {
		output.send(sid, uid, !input.value);
		input.reset();
	}
}

void not_e::store_user_state(void *file)
{
	char value = input.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
}

void not_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	input.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
}

void not_e::system()
{
	entity_t::system();
}
