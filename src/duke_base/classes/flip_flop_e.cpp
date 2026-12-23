// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/flip_flop_e.h"
#include "game/gen/game_module_t.h"

void flip_flop_e::store_user_state(void *a1)
{
	char v1 = input.value;
	vfs_write(a1, &v1, 1);
	v1 = reset.value;
	vfs_write(a1, &v1, 1);
	v1 = output.value;
	vfs_write(a1, &v1, 1);
}

void flip_flop_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	input.value = v1;
	vfs_read(a1, &v1, 1);
	reset.value = v1;
	vfs_read(a1, &v1, 1);
	output.value = v1;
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
