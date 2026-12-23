// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/monst_rat_e.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>

const char *classname_monst_rat = "monst_rat";

monst_anim_set_t monst_rat_e::anims;

void monst_rat_e::destroy()
{
	class_12c940::destroy();
}

monst_rat_e::monst_rat_e()
{
	monst_type = 1;
}

monst_rat_e::~monst_rat_e()
{
}

void monst_rat_e::init()
{
	class_12c940::init();
	field_b60 = 0.5f;
}

void monst_rat_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (!flags.dead) {
		if (rand() % 2)
			sub_37a70("sounds/e03/monst/rat01.ogg", 5, 15);
		else
			sub_37a70("sounds/e03/monst/rat02.ogg", 5, 15);
	}
}

void monst_rat_e::vf_192(bool gib, bool in_front, int chance, int type)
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
		decal_place(server, get_world_pos(), to, &matcher, "scripts/monst/rat_squish.sc", &params, 0, -1.0f);
	}
	if (sound && snd_playing(sound))
		snd_stop(sound);
}
