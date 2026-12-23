// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/monst_gator_e.h"
#include "game/gen/class_12c940.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gator = "monst_gator";

monst_anim_set_t monst_gator_e::anims;

monst_gator_e::monst_gator_e()
{
	monst_type = 2;
}

monst_gator_e::~monst_gator_e()
{
}

void monst_gator_e::init()
{
	class_12c940::init();
}

void monst_gator_e::destroy()
{
	class_12c940::destroy();
}

void monst_gator_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
	} else {
		class_12b838::c_handler();
		if (pending_signal != SIG_term && !flags.dead) {
			sub_37a70("sounds/e02/monst/gator.ogg", 5, 15);
		}
	}
}

void monst_gator_e::vf_192(bool gib, bool in_front, int chance, int type)
{
	class_12b838::vf_192(gib, in_front, chance, type);
	if (flags.stomped) {
		tmatcher_t matcher;
		decal_params_t params;
		game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
		matcher.reset_rules(false);
		matcher.deny_superset(0x100, 0x10000, false);
		matcher.deny_superset(0x100, 0x20000, false);
		matcher.accept_superset(0x100, 0, true);
		vec3_t to = get_world_pos() - vec3_t(0.0f, 50.0f, 0.0f);
		decal_place(server, get_world_pos(), to, &matcher, "scripts/monst/gator_squish.sc", &params, 0, -1.0f);
	}
	if (sound && snd_playing(sound))
		snd_stop(sound);
}
