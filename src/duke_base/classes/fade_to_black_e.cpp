// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/fade_to_black_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_fade_to_black = "fade_to_black";

static const int def_fadetype = 0;
static const char *enum_fadetype[] = { "Fade In", (const char *)0, "Fade Out", (const char *)1, 0 };
static float def_fadetime = 1.0f;

evalue_def_t fade_to_black_e::evd_fadetime = { &object_e::evd_useable, "fadetime", 0, &def_fadetime, ET_REAL, 0x0, 4, -1, offsetof(fade_to_black_e, fadetime), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fade_to_black_e::evd_fadetype = { &fade_to_black_e::evd_fadetime, "fadetype", 0, &def_fadetype, ET_ENUM, 0x0, sizeof(int), -1, offsetof(fade_to_black_e, fadetype), -1, -1, 0, ME_INT, (void *)enum_fadetype };

void fade_to_black_e::destroy()
{
	entity_t::destroy();
}

fade_to_black_e::fade_to_black_e()
{
	type |= 0x200000;
	fadetime = def_fadetime;
	field_a18 = 0.0f;
	fadetype = 0;
	trigger.assign(PA_input);
	trigger.set_type(PT_logical);
	regp(&trigger, "trigger");
	finished.assign(PA_output);
	finished.set_type(PT_logical);
	regp(&finished, "finished");
}

void fade_to_black_e::init()
{
	object_e::init();
	field_a18 = 0.0f;
	trigger.changed = 0;
}

fade_to_black_e::~fade_to_black_e()
{
}

void fade_to_black_e::c_handler()
{
	entity_t::c_handler();
	if (trigger.changed && trigger.value) {
		trigger.changed = 0;
		trigger.value = 0;
		field_a18 = fadetime;
	}
	if (field_a18 != 0.0f) {
		field_a18 -= (float)server->loc_tdelta;
		if (field_a18 < 0.0f) {
			field_a18 = 0.0f;
			finished.send(sid, uid, 1);
		}
		game_module->sub_e7170(fadetype ? 1.0f - field_a18 / fadetime : field_a18 / fadetime, false, false);
	}
}

void fade_to_black_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_a18, 4);
	vfs_write(file, &trigger.changed, 4);
	vfs_write(file, &trigger.value, 4);
}

void fade_to_black_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &field_a18, 4);
	vfs_read(file, &trigger.changed, 4);
	vfs_read(file, &trigger.value, 4);
}
