// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/rnd_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_min_range = 0;
static const int def_max_range = 1;

evalue_def_t rnd_e::evd_min_range = { &entity_t::evd_run_visible, "min_range", 0, &def_min_range, ET_INT, 0x0, sizeof(int), -1, offsetof(rnd_e, min_range), -1, -1, 0, ME_INT, 0 };
evalue_def_t rnd_e::evd_max_range = { &rnd_e::evd_min_range, "max_range", 0, &def_max_range, ET_INT, 0x0, sizeof(int), -1, offsetof(rnd_e, max_range), -1, -1, 0, ME_INT, 0 };

rnd_e::rnd_e()
{
	regp(&output, "output");
	output.assign(PA_output);
	output.set_type(PT_analog);
	regp(&trigger, "trigger");
	trigger.set_type(PT_analog);
	min_range = 0;
	max_range = 1;
	field_1b4 = false;
}

rnd_e::~rnd_e()
{
}

evalue_def_t *rnd_e::get_evalue_root()
{
	return &evd_max_range;
}

const char *rnd_e::get_classname()
{
	return "rnd";
}

void rnd_e::handler()
{
	if (trigger.changed) {
		field_1b4 = trigger.value != 0;
		trigger.reset();
	}
	if (field_1b4) {
		int value = min_range;
		if (max_range - value == 1) {
			if (rand() > 0x3fff)
				value = max_range;
			else
				value = min_range;
		} else
			value += (int)floor(((float (*)())sys_rand)() * ((max_range - min_range) + 0.99999f));
		output.send(sid, uid, value);
	}
	field_1b4 = false;
}

void rnd_e::store_user_state(void *file)
{
	char value = trigger.value;
	vfs_write(file, &value, 1);
	value = output.value;
	vfs_write(file, &value, 1);
	value = field_1b4;
	vfs_write(file, &value, 1);
}

void rnd_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	trigger.value = value;
	vfs_read(file, &value, 1);
	output.value = value;
	vfs_read(file, &value, 1);
	field_1b4 = value;
}

void rnd_e::system()
{
	entity_t::system();
}
