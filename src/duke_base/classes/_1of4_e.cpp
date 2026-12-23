// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/_1of4_e.h"
#include "game/gen/game_module_t.h"

_1of4_e::_1of4_e()
{
	regp(&input, "input");
	input.set_type(PT_analog);
	regp(&output0, "output0");
	output0.assign(PA_output);
	regp(&output1, "output1");
	output1.assign(PA_output);
	regp(&output2, "output2");
	output2.assign(PA_output);
	regp(&output3, "output3");
	output3.assign(PA_output);
	field_2ec = -1;
}

_1of4_e::~_1of4_e()
{
}

const char *_1of4_e::get_classname()
{
	return "1of4";
}

void _1of4_e::handler()
{
	if (input.changed) {
		if (field_2ec != input.value) {
			switch (field_2ec) {
			case 0:
				output0.send(sid, uid, 0);
				break;
			case 1:
				output1.send(sid, uid, 0);
				break;
			case 2:
				output2.send(sid, uid, 0);
				break;
			case 3:
				output3.send(sid, uid, 0);
				break;
			}
		}
		switch (input.value) {
		case 0:
			output0.send(sid, uid, 1);
			break;
		case 1:
			output1.send(sid, uid, 1);
			break;
		case 2:
			output2.send(sid, uid, 1);
			break;
		case 3:
			output3.send(sid, uid, 1);
			break;
		}
		field_2ec = input.value;
		input.reset();
	}
}

void _1of4_e::store_user_state(void *a1)
{
	char v1 = output0.value;
	vfs_write(a1, &v1, 1);
	v1 = output1.value;
	vfs_write(a1, &v1, 1);
	v1 = output2.value;
	vfs_write(a1, &v1, 1);
	v1 = output3.value;
	vfs_write(a1, &v1, 1);
	v1 = input.value;
	vfs_write(a1, &v1, 1);
}

void _1of4_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	output0.value = v1;
	vfs_read(a1, &v1, 1);
	output1.value = v1;
	vfs_read(a1, &v1, 1);
	output2.value = v1;
	vfs_read(a1, &v1, 1);
	output3.value = v1;
	vfs_read(a1, &v1, 1);
	input.value = v1;
}

void _1of4_e::system()
{
	entity_t::system();
}
