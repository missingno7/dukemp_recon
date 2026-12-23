// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/scale_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_input_min = 0;
static const int def_output_min = 0;
static const int def_input_max = 0;
static const int def_output_max = 0;
static const bool def_wrap_input = false;

evalue_def_t scale_e::evd_input_min = { &entity_t::evd_run_visible, "input_min", 0, &def_input_min, ET_INT, 0x0, sizeof(int), -1, offsetof(scale_e, input_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_output_min = { &scale_e::evd_input_min, "output_min", 0, &def_output_min, ET_INT, 0x0, sizeof(int), -1, offsetof(scale_e, output_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_input_max = { &scale_e::evd_output_min, "input_max", 0, &def_input_max, ET_INT, 0x0, sizeof(int), -1, offsetof(scale_e, input_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_output_max = { &scale_e::evd_input_max, "output_max", 0, &def_output_max, ET_INT, 0x0, sizeof(int), -1, offsetof(scale_e, output_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t scale_e::evd_wrap_input = { &scale_e::evd_output_max, "wrap_input", 0, &def_wrap_input, ET_BOOL, 0x0, 1, -1, offsetof(scale_e, wrap_input), -1, -1, 0, ME_BOOL, 0 };

void scale_e::handler()
{
}

scale_e::scale_e()
{
	regp(&input, "input");
	regp(&output, "output");
	output.assign(PA_output);
	output.set_type(PT_analog);
	input.set_type(PT_analog);
	input_min = 0;
	output_min = 0;
	input_max = 0;
	output_max = 0;
	wrap_input = false;
}

scale_e::~scale_e()
{
}

void scale_e::system()
{
	entity_t::system();
}

evalue_def_t *scale_e::get_evalue_root()
{
	return &evd_wrap_input;
}

const char *scale_e::get_classname()
{
	return "scale";
}

void scale_e::store_user_state(void *file)
{
	vfs_write(file, &input.value, 4);
	vfs_write(file, &output.value, 4);
}

void scale_e::restore_user_state(void *file)
{
	vfs_read(file, &input.value, 4);
	vfs_read(file, &output.value, 4);
}
