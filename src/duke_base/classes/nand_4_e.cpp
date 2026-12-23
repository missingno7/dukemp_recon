// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/nand_4_e.h"
#include "game/gen/game_module_t.h"

nand_4_e::nand_4_e()
{
	regp(&input1, "input1");
	regp(&input2, "input2");
	regp(&input3, "input3");
	regp(&input3, "input4");
	regp(&output, "output");
	output.assign(PA_output);
}

nand_4_e::~nand_4_e()
{
}

const char *nand_4_e::get_classname()
{
	return "nand_4";
}

void nand_4_e::handler()
{
	if (input1.changed || input2.changed || input3.changed || field_21c.changed) {
		output.send(sid, uid, (input1.value && input2.value && input3.value && field_21c.value));
		input1.reset();
		input2.reset();
		input3.reset();
		field_21c.reset();
	}
}

void nand_4_e::store_user_state(void *file)
{
	char value = input1.value;
	vfs_write(file, &value, 1);
	value = input2.value;
	vfs_write(file, &value, 1);
	value = input3.value;
	vfs_write(file, &value, 1);
	value = field_21c.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
}

void nand_4_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	input1.value = value;
	vfs_read(file, &value, 1);
	input2.value = value;
	vfs_read(file, &value, 1);
	input3.value = value;
	vfs_read(file, &value, 1);
	field_21c.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
}

void nand_4_e::system()
{
	entity_t::system();
}
