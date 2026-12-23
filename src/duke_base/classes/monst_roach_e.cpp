// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/monst_roach_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_roach = "monst_roach";

monst_anim_set_t monst_roach_e::anims;

monst_roach_e::monst_roach_e()
{
	field_ef0 = 0;
	field_ef4 = 0;
	field_ef8 = 0;
	flags.bit_14 = true;
	monst_type = 3;
}

monst_roach_e::~monst_roach_e()
{
}

void monst_roach_e::init()
{
	class_12c940::init();
	field_b60 = 0.25f;
	field_ef0 = snd_new("sounds/e03/monst/roachwlk01.ogg", 1, server);
	field_ef4 = snd_new("sounds/e03/monst/roachwlk02.ogg", 1, server);
	field_ef8 = snd_new("sounds/e03/monst/roachwlk03.ogg", 1, server);
	field_efc = 1;
	field_f00 = 0.0f;
}

void monst_roach_e::destroy()
{
	if (field_ef0) {
		snd_delete(field_ef0);
		field_ef0 = 0;
	}
	if (field_ef4) {
		snd_delete(field_ef4);
		field_ef4 = 0;
	}
	if (field_ef8) {
		snd_delete(field_ef8);
		field_ef8 = 0;
	}
	class_12c940::destroy();
}

void monst_roach_e::vf_144()
{
	class_12c940::vf_144();
	mass.coll_matcher.deny_superset(2, 0x10000000, false);
	mass.stop_matcher.deny_superset(2, 0x10000000, false);
}

void monst_roach_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	float time = server->loc_time;
	if (!flags.dead && anim >= 15 && anim <= 16) {
		if (time > field_f00) {
			if (field_efc == 1) {
				snd_position(field_ef0, mass.r_position);
				snd_play(field_ef0);
				field_f00 = time + 0.03f;
			} else if (field_efc == 2) {
				snd_position(field_ef4, mass.r_position);
				snd_play(field_ef4);
				field_f00 = time + 0.03f;
			} else {
				snd_position(field_ef8, mass.r_position);
				snd_play(field_ef8);
				field_f00 = time + 0.225f;
			}
			field_efc++;
			if (field_efc > 3)
				field_efc = 1;
		}
	}
}

void monst_roach_e::vf_192(bool gib, bool in_front, int chance, int type)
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
		decal_place(server, get_world_pos(), to, &matcher, "scripts/monst/roach_squish.sc", &params, 0, -1.0f);
	}
	if (field_ef0 && snd_playing(field_ef0))
		snd_stop(field_ef0);
	if (field_ef4 && snd_playing(field_ef4))
		snd_stop(field_ef4);
	if (field_ef8 && snd_playing(field_ef8))
		snd_stop(field_ef8);
}
