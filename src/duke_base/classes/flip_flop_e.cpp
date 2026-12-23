// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/flip_flop_e.h"
#include "game/gen/game_module_t.h"

void flip_flop_e::store_user_state(void *file)
{
	char value = input.value;
	vfs_write(file, &value, 1);
	value = reset.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
}

void flip_flop_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	input.value = value;
	vfs_read(file, &value, 1);
	reset.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
}

flip_flop_e::flip_flop_e()
{
	regp(&input, "input");
	regp(&reset, "reset");
	regp(&output, "output");
	output.assign(PA_output);
}

flip_flop_e::~flip_flop_e()
{
}

void flip_flop_e::system()
{
	entity_t::system();
}

const char *flip_flop_e::get_classname()
{
	return "flip-flop";
}

void flip_flop_e::handler()
{
	if (reset.changed) {
		if (reset.value) {
			output.send(sid, uid, 0);
		}
		reset.reset();
		reset.value = 0;
	}
	if (input.changed && input.value) {
		output.send(sid, uid, !output.value);
		input.reset();
	}
}
