// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/cmp_set_e.h"
#include <string.h>
#include "p3/if_mm.h"
#include "p3/p3_system.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_cmp_set = "cmp_set";

static const char *const enum_compare_type[] = { "In Set", (const char *)0, "Not in set", (const char *)1, 0 };
static const char *const enum_signal_type[] = { "True & False", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static int def_compare_type = 0;
static int def_signal_type = 0;
static bool def_pass_through = false;

evalue_def_t cmp_set_e::evd_compare_type = { &entity_t::evd_run_visible, "compare_type", 0, &def_compare_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(cmp_set_e, compare_type), -1, -1, 0, ME_INT, (void *)enum_compare_type };
evalue_def_t cmp_set_e::evd_values = { &cmp_set_e::evd_compare_type, "values", 0, "1", ET_STRING, 0x0, 4, -1, offsetof(cmp_set_e, values), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t cmp_set_e::evd_pass_through = { &cmp_set_e::evd_values, "pass_through", 0, &def_pass_through, ET_BOOL, 0x0, 1, -1, offsetof(cmp_set_e, pass_through), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t cmp_set_e::evd_signal_type = { &cmp_set_e::evd_pass_through, "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(cmp_set_e, signal_type), -1, -1, 0, ME_INT, (void *)enum_signal_type };

cmp_set_e::cmp_set_e()
{
	type_user |= 0x200000;
	input.assign(PA_input);
	input.set_type(PT_analog);
	regp(&input, "input");
	output.assign(PA_output);
	output.set_type(PT_analog);
	regp(&output, "output");
	values.set("1");
	compare_type = def_compare_type;
	signal_type = def_signal_type;
	pass_through = def_pass_through;
	count = 0;
	set = 0;
}

cmp_set_e::~cmp_set_e()
{
}

void cmp_set_e::init()
{
	char *p;

	entity_t::init();
	char *str = (char *)mem_sys_alloc(values.get_length() + 1);
	strcpy(str, values.get_text());
	count = 0;
	p = strtok(str, ",");
	while (p) {
		p = strtok(0, ",");
		count++;
	}
	set = (int *)mem_sys_alloc(count * sizeof(int));
	int *value = set;
	strcpy(str, values.get_text());
	for (p = strtok(str, ","); p; p = strtok(0, ",")) {
		*value++ = v_atoi(p);
	}
	mem_sys_free(str);
}

void cmp_set_e::destroy()
{
	entity_t::destroy();
	mem_sys_free(set);
}

void cmp_set_e::handler()
{
	if (input.changed) {
		input.reset();
		bool result = sub_abf40();
		if (!signal_type || (signal_type == 1 && result) || (signal_type == 2 && !result)) {
			if (pass_through && result)
				output.send(sid, uid, input.value);
			else
				output.send(sid, uid, result);
		}
	}
}

bool cmp_set_e::sub_abf40()
{
	for (int i = 0; i < count; i++) {
		if (def_compare_type == 0) {
			if (input.value == set[i]) {
				return true;
			}
		} else if (def_compare_type == 1) {
			if (input.value == set[i]) {
				return false;
			}
		}
	}
	return def_compare_type == 0 ? false : true;
}
