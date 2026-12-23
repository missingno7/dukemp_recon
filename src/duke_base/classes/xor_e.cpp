// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/xor_e.h"
#include "game/gen/game_module_t.h"

xor_e::xor_e()
{
	regp(&input1, "input1");
	regp(&input2, "input2");
	regp(&output, "output");
	output.assign(PA_output);
}

xor_e::~xor_e()
{
}

const char *xor_e::get_classname()
{
	return "xor";
}

void xor_e::handler()
{
	if (input1.changed || input2.changed) {
		output.send(sid, uid, (input2.value ^ input1.value));
		input1.reset();
		input2.reset();
	}
}

void xor_e::store_user_state(void *file)
{
	char value = input1.value;
	vfs_write(file, &value, 1);
	value = input2.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
}

void xor_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	input1.value = value;
	vfs_read(file, &value, 1);
	input2.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
}

void xor_e::system()
{
	entity_t::system();
}
