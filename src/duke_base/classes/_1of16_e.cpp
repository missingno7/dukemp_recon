// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/_1of16_e.h"
#include "game/gen/game_module_t.h"

void _1of16_e::system()
{
}

_1of16_e::_1of16_e()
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
	regp(&output10, "output10");
	output10.assign(PA_output);
	regp(&output11, "output11");
	output11.assign(PA_output);
	regp(&output12, "output12");
	output12.assign(PA_output);
	regp(&output13, "output13");
	output13.assign(PA_output);
	regp(&output14, "output14");
	output14.assign(PA_output);
	regp(&output15, "output15");
	output15.assign(PA_output);
	field_7cc = -1;
}

const char *_1of16_e::get_classname()
{
	return "1of16";
}

_1of16_e::~_1of16_e()
{
}

void _1of16_e::handler()
{
	if (input.changed) {
		if (field_7cc != input.value) {
			switch (field_7cc) {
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
			case 10:
				output10.send(sid, uid, 0);
				break;
			case 11:
				output11.send(sid, uid, 0);
				break;
			case 12:
				output12.send(sid, uid, 0);
				break;
			case 13:
				output13.send(sid, uid, 0);
				break;
			case 14:
				output14.send(sid, uid, 0);
				break;
			case 15:
				output15.send(sid, uid, 0);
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
		case 10:
			output10.send(sid, uid, 1);
			break;
		case 11:
			output11.send(sid, uid, 1);
			break;
		case 12:
			output12.send(sid, uid, 1);
			break;
		case 13:
			output13.send(sid, uid, 1);
			break;
		case 14:
			output14.send(sid, uid, 1);
			break;
		case 15:
			output15.send(sid, uid, 1);
			break;
		}
		field_7cc = input.value;
		input.reset();
	}
}

void _1of16_e::store_user_state(void *a1)
{
	char v1 = output0.value;
	vfs_write(a1, &v1, 1);
	v1 = output1.value;
	vfs_write(a1, &v1, 1);
	v1 = output2.value;
	vfs_write(a1, &v1, 1);
	v1 = output3.value;
	vfs_write(a1, &v1, 1);
	v1 = output4.value;
	vfs_write(a1, &v1, 1);
	v1 = output5.value;
	vfs_write(a1, &v1, 1);
	v1 = output6.value;
	vfs_write(a1, &v1, 1);
	v1 = output7.value;
	vfs_write(a1, &v1, 1);
	v1 = output8.value;
	vfs_write(a1, &v1, 1);
	v1 = output9.value;
	vfs_write(a1, &v1, 1);
	v1 = output10.value;
	vfs_write(a1, &v1, 1);
	v1 = output11.value;
	vfs_write(a1, &v1, 1);
	v1 = output12.value;
	vfs_write(a1, &v1, 1);
	v1 = output13.value;
	vfs_write(a1, &v1, 1);
	v1 = output14.value;
	vfs_write(a1, &v1, 1);
	v1 = output15.value;
	vfs_write(a1, &v1, 1);
	v1 = input.value;
	vfs_write(a1, &v1, 1);
}

void _1of16_e::restore_user_state(void *a1)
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
	output4.value = v1;
	vfs_read(a1, &v1, 1);
	output5.value = v1;
	vfs_read(a1, &v1, 1);
	output6.value = v1;
	vfs_read(a1, &v1, 1);
	output7.value = v1;
	vfs_read(a1, &v1, 1);
	output8.value = v1;
	vfs_read(a1, &v1, 1);
	output9.value = v1;
	vfs_read(a1, &v1, 1);
	output10.value = v1;
	vfs_read(a1, &v1, 1);
	output11.value = v1;
	vfs_read(a1, &v1, 1);
	output12.value = v1;
	vfs_read(a1, &v1, 1);
	output13.value = v1;
	vfs_read(a1, &v1, 1);
	output14.value = v1;
	vfs_read(a1, &v1, 1);
	output15.value = v1;
	vfs_read(a1, &v1, 1);
	input.value = v1;
}
