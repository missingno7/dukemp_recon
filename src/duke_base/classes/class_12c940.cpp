// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/class_12c940.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include <stdlib.h>
#include "game/gen/actor_gibs_e.h"
#include "game/ai_server.h"
#include "p3/p3_defs.h"

static int def_morph_target_level = 1;

evalue_def_t class_12c940::evd_morph_target_level = { class_12b838::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, offsetof(class_12c940, morph_target_level), -1, -1, 0, ME_INT, 0 };

void class_12c940::touch(colldesc_t *a1)
{
	class_137378::touch(a1);
}

evalue_def_t *class_12c940::get_evalue_root()
{
	return &evd_morph_target_level;
}

class_12c940::class_12c940()
{
	type_user |= 64;
	flags.shrunk = true;
	flags.can_morph = true;
	sound_time = 0.0f;
	sound = 0;
	sound_name = 0;
	field_bdc = 2;
	morph_target_level = def_morph_target_level;
}

class_12c940::~class_12c940()
{
}

void class_12c940::init()
{
	class_12b838::init();
	morph->target_level = morph_target_level;
}

void class_12c940::vf_144()
{
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 128, false);
	mass.stop_matcher.deny_superset(2, 32, false);
	mass.stop_matcher.deny_superset(2, 0x100, false);
	mass.stop_matcher.accept_superset(2, 64, true);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 128, false);
	mass.coll_matcher.deny_superset(2, 0x100, false);
}

void class_12c940::destroy()
{
	class_12b838::destroy();
	if (sound) {
		snd_delete(sound);
		sound = 0;
	}
}

void class_12c940::vf_149()
{
	if (state < 20) {
		if (flags.alert) {
			sub_2ea30(0.0f, false);
		}
		if (!on_ground) {
			state = 9;
		} else {
			vf_154();
			if (anim != 14 && anim != 13 && state != 13 && state != 12) {
				vf_166();
				vf_165();
			} else {
				next_state_time = server->loc_time;
			}
		}
	}
}

vec3_t class_12c940::vf_184(int a1)
{
	object_e *target = game_module->sub_e6cf0(server)->nearest_target(this);
	if (target && target->get_world_pos().dist_squared(mass.r_position) < 1000.0f * 1000.0f)
		return target->get_world_pos();
	return class_12bbc0::vf_184(a1);
}

void class_12c940::sub_37a70(const char *name, int min, int max)
{
	if (get_time() > sound_time) {
		if (!sound || !snd_playing(sound)) {
			if (!sound_name || name != sound_name) {
				if (sound)
					snd_delete(sound);
				sound = snd_new(name, 1, server);
				sound_name = name;
			}
			if (sound) {
				snd_position(sound, get_world_pos());
				snd_play(sound);
			}
			sound_time = (float)get_time() + rand() % (max - min) + min;
		}
	}
}

void class_12c940::vf_194(bool a1)
{
	if (!flags.gibbed && death_type != 3) {
		if (!a1 && health > -30.0f)
			return;
		if (atoi(cvar_get("g_gore")->get_value())) {
			actor_gibs_e *gibs = (actor_gibs_e *)game_module->sub_e9120(server, classname_actor_gibs, 0);
			if (gibs) {
				gibs->sub_6b5c0("chunks");
				gibs->spread = true;
				gibs->space = mass.dimensions;
				if (monst_type == 2) {
					gibs->force_multiplier = 1.0f;
					gibs->amount_min = 12;
					gibs->amount_max = 13;
					gibs->size_min = 0.5f;
					gibs->size_max = 1.0f;
					gibs->flare_degree = 180.0f;
				} else if (monst_type == 0) {
					gibs->force_multiplier = 0.8f;
					gibs->amount_min = 5;
					gibs->amount_max = 7;
					gibs->size_min = 0.4f;
					gibs->size_max = 0.8f;
					gibs->flare_degree = 160.0f;
				} else {
					if (monst_type == 3)
						gibs->puss = true;
					gibs->force_multiplier = 0.6f;
					gibs->amount_min = 2;
					gibs->amount_max = 3;
					gibs->size_min = 0.2f;
					gibs->size_max = 0.4f;
					gibs->flare_degree = 140.0f;
				}
				gibs->mass.r_position = mass.r_position;
				gibs->puss = flags.bit_14;
				gibs->init();
			}
			flags.gibbed = true;
			draw_enabled = false;
			field_b80 = 1;
		}
		mass.physics = 0;
	}
}
