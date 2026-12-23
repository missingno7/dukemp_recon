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

void not_e::store_user_state(void *a1)
{
	char v1 = input.value;
	vfs_write(a1, &v1, 1);
	v1 = output.value;
	vfs_write(a1, &v1, 1);
}

void not_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	input.value = v1;
	vfs_read(a1, &v1, 1);
	output.value = v1;
}

void not_e::system()
{
	entity_t::system();
}
