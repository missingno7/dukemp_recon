// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/cmp_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const char *const enum_compare_type[] = { "A > B", (const char *)0, "A < B", (const char *)1, "A = B", (const char *)2, "A >= B", (const char *)3, "A <= B", (const char *)4, "A != B", (const char *)5, "A % B", (const char *)6, 0 };
static const char *const enum_signal_type[] = { "Result", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static const int def_compare_type = 0;
static const int def_signal_type = 0;
static const int def_default_A = 0;
static const int def_default_B = 0;

evalue_def_t cmp_e::evd_compare_type = { &entity_t::evd_run_visible, "compare_type", 0, &def_compare_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(cmp_e, compare_type), -1, -1, 0, ME_INT, (void *)enum_compare_type };
evalue_def_t cmp_e::evd_signal_type = { &cmp_e::evd_compare_type, "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(cmp_e, signal_type), -1, -1, 0, ME_INT, (void *)enum_signal_type };
evalue_def_t cmp_e::evd_default_A = { &cmp_e::evd_signal_type, "default_A", 0, &def_default_A, ET_INT, 0x0, sizeof(int), -1, offsetof(cmp_e, default_A), -1, -1, 0, ME_INT, 0 };
evalue_def_t cmp_e::evd_default_B = { &cmp_e::evd_default_A, "default_B", 0, &def_default_B, ET_INT, 0x0, sizeof(int), -1, offsetof(cmp_e, default_B), -1, -1, 0, ME_INT, 0 };

cmp_e::cmp_e()
{
	compare_type = 0;
	signal_type = 0;
	regp(&input_A, "input_A");
	regp(&input_B, "input_B");
	regp(&output, "output");
	output.assign(PA_output);
	default_A = 0;
	default_B = 0;
}

cmp_e::~cmp_e()
{
}

void cmp_e::system()
{
	entity_t::system();
}

evalue_def_t *cmp_e::get_evalue_root()
{
	return &evd_default_B;
}

const char *cmp_e::get_classname()
{
	return "cmp";
}

void cmp_e::init()
{
	entity_t::init();
	input_A.receive(sid, uid, default_A);
	input_B.receive(sid, uid, default_B);
	input_A.changed = input_B.changed = 1;
}

void cmp_e::handler()
{
	if (input_A.changed || input_B.changed) {
		unsigned long result;
		switch (compare_type) {
		case 0:
			result = input_A.value > input_B.value;
			break;
		case 1:
			result = input_A.value < input_B.value;
			break;
		case 2:
			result = input_A.value == input_B.value;
			break;
		case 3:
			result = input_A.value >= input_B.value;
			break;
		case 4:
			result = input_A.value <= input_B.value;
			break;
		case 5:
			result = input_A.value != input_B.value;
			break;
		case 6:
			result = input_B.value ? input_A.value % input_B.value : 0;
			break;
		default:
			error("unknown cmp_type");
			return;
		}
		if (signal_type == 0 || (signal_type == 1 && result) || (signal_type == 2 && !result))
			output.send(sid, uid, result);
		input_A.reset();
		input_B.reset();
	}
}

void cmp_e::store_user_state(void *file)
{
	vfs_write(file, &input_A.value, 4);
	vfs_write(file, &input_A.changed, 4);
	vfs_write(file, &input_B.value, 4);
	vfs_write(file, &input_B.changed, 4);
	vfs_write(file, &output.value, 4);
}

void cmp_e::restore_user_state(void *file)
{
	vfs_read(file, &input_A.value, 4);
	vfs_read(file, &input_A.changed, 4);
	vfs_read(file, &input_B.value, 4);
	vfs_read(file, &input_B.changed, 4);
	vfs_read(file, &output.value, 4);
}
