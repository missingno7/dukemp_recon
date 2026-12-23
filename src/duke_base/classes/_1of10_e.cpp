// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/_1of10_e.h"
#include "game/gen/game_module_t.h"

void _1of10_e::system()
{
}

_1of10_e::_1of10_e()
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
	regp(&output4, "output4");
	output4.assign(PA_output);
	regp(&output5, "output5");
	output5.assign(PA_output);
	regp(&output6, "output6");
	output6.assign(PA_output);
	regp(&output7, "output7");
	output7.assign(PA_output);
	regp(&output8, "output8");
	output8.assign(PA_output);
	regp(&output9, "output9");
	output9.assign(PA_output);
	field_55c = -1;
}

_1of10_e::~_1of10_e()
{
}

const char *_1of10_e::get_classname()
{
	return "1of10";
}

void _1of10_e::handler()
{
	if (input.changed) {
		if (field_55c != input.value) {
			switch (field_55c) {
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
			case 4:
				output4.send(sid, uid, 0);
				break;
			case 5:
				output5.send(sid, uid, 0);
				break;
			case 6:
				output6.send(sid, uid, 0);
				break;
			case 7:
				output7.send(sid, uid, 0);
				break;
			case 8:
				output8.send(sid, uid, 0);
				break;
			case 9:
				output9.send(sid, uid, 0);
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
		case 4:
			output4.send(sid, uid, 1);
			break;
		case 5:
			output5.send(sid, uid, 1);
			break;
		case 6:
			output6.send(sid, uid, 1);
			break;
		case 7:
			output7.send(sid, uid, 1);
			break;
		case 8:
			output8.send(sid, uid, 1);
			break;
		case 9:
			output9.send(sid, uid, 1);
			break;
		}
		field_55c = input.value;
		input.reset();
	}
}

void _1of10_e::store_user_state(void *file)
{
	char value = output0.value;
	vfs_write(file, &value, 1);
	value = output1.value;
	vfs_write(file, &value, 1);
	value = output2.value;
	vfs_write(file, &value, 1);
	value = output3.value;
	vfs_write(file, &value, 1);
	value = output4.value;
	vfs_write(file, &value, 1);
	value = output5.value;
	vfs_write(file, &value, 1);
	value = output6.value;
	vfs_write(file, &value, 1);
	value = output7.value;
	vfs_write(file, &value, 1);
	value = output8.value;
	vfs_write(file, &value, 1);
	value = output9.value;
	vfs_write(file, &value, 1);
	value = input.value;
	vfs_write(file, &value, 1);
}

void _1of10_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	output0.value = value;
	vfs_read(file, &value, 1);
	output1.value = value;
	vfs_read(file, &value, 1);
	output2.value = value;
	vfs_read(file, &value, 1);
	output3.value = value;
	vfs_read(file, &value, 1);
	output4.value = value;
	vfs_read(file, &value, 1);
	output5.value = value;
	vfs_read(file, &value, 1);
	output6.value = value;
	vfs_read(file, &value, 1);
	output7.value = value;
	vfs_read(file, &value, 1);
	output8.value = value;
	vfs_read(file, &value, 1);
	output9.value = value;
	vfs_read(file, &value, 1);
	input.value = value;
}
