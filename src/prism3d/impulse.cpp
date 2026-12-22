// Impulses: named values that triggers push and the game reads. Addresses 0x68c0-0x6abc.
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "p3/p3_math.h"
#include <stdlib.h>
#include <string.h>

static void imp_alias_f();

static cmd_t imp_alias_cmd = { "imp_alias", imp_alias_f };

impulse_t::impulse_t()
{
	for (int i = 0; i < 4; i++) {
		value[i] = 0;
		scale[i] = 1.0f;
		limit[i] = 99999.0f;
		unk_30[i] = 0;
	}
	refs = 0;
}

void impulse_t::add(int slot, float amount)
{
	float v = amount + value[slot];

	value[slot] = V_MIN(v, limit[slot]);
}

void impulse_t::reset()
{
	if (refs)
		for (int i = 0; i < 4; i++) {
			unk_30[i] = 0;
			value[i] = 0;
		}
}

impulse_t impulses[IMPULSES];

P3_EXPORT void inp_reset_impulses()
{
	impulse_t *imp = impulses;

	for (int i = 0; i < IMPULSES; i++, imp++)
		imp->reset();
}

static void imp_alias_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();
	int i;

	if (argc < 3) {
		error("imp_alias : bad args");
		return;
	}
	i = v_atoi(argv[1]);
	if (i < 0 || i > IMPULSES)
		error("unknown impulse alias");
	v_strncpy0(impulses[i].alias, argv[2], sizeof(impulses[i]));
}

P3_EXPORT void inp_init_impulses()
{
	inp_reset_impulses();
	cmd_register_command(&imp_alias_cmd);
}

P3_EXPORT float inp_impulse_value(int i, int slot)
{
	return impulses[i].value[slot];
}

P3_EXPORT impulse_t *inp_impulse_get(int i)
{
	return &impulses[i];
}

P3_EXPORT impulse_t *inp_impulse_getaliased(const char *alias)
{
	for (int i = 0; i < IMPULSES; i++) {
		impulse_t *imp = &impulses[i];

		if (!_stricmp(imp->alias, alias))
			return imp;
	}
	return 0;
}

P3_EXPORT void inp_impulse_set(int i, int slot, float amount)
{
	impulses[i].add(slot, amount);
}
