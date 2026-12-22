// Key bindings: a trigger runs a command or drives an impulse. Addresses 0x6240-0x6510.
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "p3/p3_system.h"
#include <string.h>

#define MAX_BINDS 256

static bind_t binds[MAX_BINDS];

static bind_t *bind_alloc()
{
	for (int i = 0; i < MAX_BINDS; i++) {
		bind_t *b = &binds[i];

		if (!b->used)
			return b;
	}
	return 0;
}

P3_EXPORT bool bind_del(bind_t *b)
{
	for (int i = 0; i < MAX_BINDS; i++) {
		bind_t *p = &binds[i];

		if (p->used && !_stricmp(b->trigger, p->trigger)) {
			inp_trigger_name(b->trigger)->bind = 0;
			p->used = false;
			return true;
		}
	}
	return false;
}

P3_EXPORT bool bind_del_impulsealias(const char *alias, int slot)
{
	bool found = false;
	trigger_t *t = inp_trigger_impulsealias(alias, slot, 0);

	while (t) {
		t->impulse[slot]->refs--;
		t->impulse[slot] = 0;
		found = true;
		t = inp_trigger_impulsealias(alias, slot, t);
	}
	return found;
}

// Only the triggers first..last.
P3_EXPORT bool bind_del_impulsealias_rng(const char *alias, int first, int last, int slot)
{
	bool found = false;
	trigger_t *t = inp_trigger_impulsealias(alias, slot, 0);

	while (t) {
		int code = t - inp_trigger(0);
		if (code >= first && code <= last) {
			t->impulse[slot]->refs--;
			t->impulse[slot] = 0;
			found = true;
		}
		t = inp_trigger_impulsealias(alias, slot, t);
	}
	return found;
}

P3_EXPORT bool bind_del_command(const char *command)
{
	bool found = false;
	trigger_t *t = inp_trigger_command(command, 0);

	while (t) {
		found = true;
		bind_del(t->bind);
		t = inp_trigger_command(command, t);
	}
	return found;
}

P3_EXPORT bind_t *bind_get(const char *trigger)
{
	for (int i = 0; i < MAX_BINDS; i++) {
		bind_t *b = &binds[i];

		if (b->used && !_stricmp(trigger, b->trigger))
			return b;
	}
	return 0;
}

P3_EXPORT void bind_add_cmd(const char *trigger, const char *command, bool always, bool archive)
{
	trigger_t *t = inp_trigger_name(trigger);
	bind_t *b;

	if (t) {
		b = bind_get(trigger);
		if (!b)
			b = bind_alloc();
		v_strncpy0(b->trigger, trigger, sizeof(b->trigger));
		v_strncpy0(b->command, command, sizeof(b->command));
		b->always = always;
		b->archive = archive;
		b->used = true;
		t->bind = b;
	} else
		error("bind_cmd: unknown trigger %s", trigger);
}

P3_EXPORT void bind_add_imp(const char *trigger, const char *alias, int slot, bool flag)
{
	trigger_t *t = inp_trigger_name(trigger);
	impulse_t *imp;

	if (!t) {
		error("bind_imp: unknown trigger %s", trigger);
		return;
	}
	imp = inp_impulse_getaliased(alias);
	if (imp) {
		t->impulse[slot] = imp;
		t->impulse_flag[slot] = flag;
		imp->refs++;
		return;
	}
	error("bind_imp: unknown impulse alias %s", alias);
}

P3_EXPORT void bind_execute(bind_t *b)
{
	cmd_execute(b->command);
}
