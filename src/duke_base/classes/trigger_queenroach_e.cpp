// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/trigger_queenroach_e.h"
#include "game/gen/boss_queenroach_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_trigger_queenroach = "trigger_queenroach";

static const char *enum_trigger_type[] = { "Standing Battle", (const char *)1, "Running Battle", (const char *)2, 0 };
static int def_trigger_type = 1;

evalue_def_t trigger_queenroach_e::evd_trigger_type = { &entity_t::evd_run_visible, "trigger_type", 0, &def_trigger_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(trigger_queenroach_e, trigger_type), -1, -1, 0, ME_INT, (void *)enum_trigger_type };
evalue_def_t trigger_queenroach_e::evd_track_name = { &trigger_queenroach_e::evd_trigger_type, "track_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(trigger_queenroach_e, track_name), -1, -1, 0, ME_STRING, 0 };

void trigger_queenroach_e::init()
{
	entity_t::init();
	active.send(sid, uid, 0);
}

trigger_queenroach_e::trigger_queenroach_e()
{
	trigger_type = def_trigger_type;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	type |= 0x200000;
	type_user |= 0x100;
	track_name[0] = 0;
}

trigger_queenroach_e::~trigger_queenroach_e()
{
}

void trigger_queenroach_e::handler()
{
	if (active.changed && active.value) {
		sub_18d90();
		active.changed = 0;
	}
}

void trigger_queenroach_e::sub_18d90()
{
	spawn_search("s=%d?t=%d?Y=%d", sid, 2, 0x4000);
	entity_t *boss = spawn_search_get();
	if (boss) {
		((boss_queenroach_e *)boss)->set_state(trigger_type, track_name);
	}
	spawn_search_stop();
}
