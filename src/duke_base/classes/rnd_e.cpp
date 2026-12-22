// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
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

void rnd_e::store_user_state(void *a1)
{
	char v1 = trigger.value;
	vfs_write(a1, &v1, 1);
	v1 = output.value;
	vfs_write(a1, &v1, 1);
	v1 = field_1b4;
	vfs_write(a1, &v1, 1);
}

void rnd_e::restore_user_state(void *a1)
{
	char v1;
	vfs_read(a1, &v1, 1);
	trigger.value = v1;
	vfs_read(a1, &v1, 1);
	output.value = v1;
	vfs_read(a1, &v1, 1);
	field_1b4 = v1;
}

void rnd_e::system()
{
	entity_t::system();
}
