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

void xor_e::store_user_state(void *a1)
{
	char v1 = input1.value;
	vfs_write(a1, &v1, 1);
	v1 = input2.value;
	vfs_write(a1, &v1, 1);
	v1 = output.value;
	vfs_write(a1, &v1, 1);
}

void xor_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	input1.value = v1;
	vfs_read(a1, &v1, 1);
	input2.value = v1;
	vfs_read(a1, &v1, 1);
	output.value = v1;
}

void xor_e::system()
{
	entity_t::system();
}
