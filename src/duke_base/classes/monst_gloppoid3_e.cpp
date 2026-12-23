// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/menu_command.h"
#include "game/gen/monst_gloppoid3_e.h"
#include "p3/if_rend.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gloppoid3 = "monst_gloppoid3";

void monst_gloppoid3_e::init()
{
	class_128f48::init();
	full_health = health;
	cloaked = false;
	cloak_time = 0.0f;
	uncloak_time = 0.0f;
	cloak_rate = 100.0f;
	cloak_shader = false;
	fading_in = true;
}

void monst_gloppoid3_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_128f48::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (flags.dead)
		return;
	float now = server->loc_time;
	float ratio = 1.0f;
	if (health > 0.0f)
		ratio = full_health / health;
	int chance = rand() % 100;
	if (cloaked) {
		if (now > uncloak_time) {
			cloaked = false;
			uncloak_time = now;
		}
	} else if (chance * ratio > 75.0f && cloak_alpha >= 0.9f) {
		cloaked = true;
		cloak_time = now;
		float delay = (rand() % 100) * 0.01f;
		uncloak_time = delay * ratio * 30.0f + now;
	}
	sub_20940();
}

void monst_gloppoid3_e::sub_20940()
{
	float now = server->loc_time;
	float alpha;
	if (cloaked) {
		alpha = 1.0f - (1.0f - cloak_time / now) * cloak_rate;
		if (alpha > 0.01f && !cloak_shader && cloak_alpha > 0.01f) {
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
			uncloak_time += (float)server->loc_tdelta;
			return;
		}
		if (!cloak_shader && cloak_alpha > 0.01f) {
			alpha = cloak_alpha - (rand() % 200) * 0.0001f;
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
			return;
		}
		if (!cloak_shader) {
			cloak_shader = true;
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3_cloak.shd", "gloppoid");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_spines_cloak.shd", "spines");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid3_cloak.shd", "armor");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_extras_cloak.shd", "gloppoid_extras");
			skmod_set_shader_by_part_name(model_inst, "models/e04/monst/gloppoid_wing_cloak.shd", "wings");
			set_alpha(0.0f);
			fading_in = true;
			cloak_alpha = 0.0f;
			return;
		}
		if (fading_in) {
			cloak_alpha += (rand() % 200) * 0.0001f;
			alpha = cloak_alpha;
			if (alpha > 1.0f) {
				fading_in = false;
				cloak_alpha = 1.0f;
				alpha = 1.0f;
			}
		} else {
			cloak_alpha -= (rand() % 200) * 0.0001f;
			alpha = cloak_alpha;
			if (alpha <= 0.0f) {
				fading_in = true;
				cloak_alpha = 0.0f;
				alpha = 0.0f;
			}
		}
		field_b64 = alpha;
		set_alpha(alpha);
	} else {
		if (!cloak_shader) {
			alpha = -((1.0f - now / uncloak_time) * cloak_rate);
			if (alpha > 0.01f) {
				if (alpha <= 1.0f && alpha - cloak_alpha < 0.01) {
					cloak_alpha = alpha;
					field_b64 = alpha;
					set_alpha(alpha);
					cloak_time += (float)server->loc_tdelta;
					return;
				}
				if (!(cloak_alpha < 0.01f)) {
					if (alpha >= 1.0f && cloak_alpha >= 1.0f) {
						alpha = 1.0f;
						cloak_alpha = alpha;
						field_b64 = alpha;
						set_alpha(alpha);
						return;
					}
					if (cloak_alpha < 1.0f) {
						alpha = cloak_alpha + (rand() % 400) * 0.0001f;
						cloak_alpha = alpha;
						field_b64 = alpha;
						set_alpha(alpha);
					}
					return;
				}
			}
			alpha = 0.01f;
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
			cloak_time += (float)server->loc_tdelta;
			return;
		}
		alpha = 1.0f - (1.0f - cloak_time / now) * cloak_rate;
		if (alpha > 0.01f && cloak_alpha > 0.01f) {
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
		} else if (cloak_alpha > 0.01f) {
			alpha = cloak_alpha - (rand() % 200) * 0.0001f;
			cloak_alpha = alpha;
			field_b64 = alpha;
			set_alpha(alpha);
		} else {
			cloak_shader = false;
			sub_206b0();
			set_alpha(0.0f);
		}
	}
}

void monst_gloppoid3_e::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &cloaked, sizeof(cloaked));
	vfs_write(file, &cloak_shader, sizeof(cloak_shader));
	vfs_write(file, &fading_in, sizeof(fading_in));
	vfs_write(file, &full_health, sizeof(full_health));
	vfs_write(file, &cloak_alpha, sizeof(cloak_alpha));
	time = cloak_time - now;
	vfs_write(file, &time, sizeof(time));
	time = uncloak_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &cloak_rate, sizeof(cloak_rate));
	class_128f48::store_user_state(file);
}

void monst_gloppoid3_e::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &cloaked, sizeof(cloaked));
	vfs_read(file, &cloak_shader, sizeof(cloak_shader));
	vfs_read(file, &fading_in, sizeof(fading_in));
	vfs_read(file, &full_health, sizeof(full_health));
	vfs_read(file, &cloak_alpha, sizeof(cloak_alpha));
	vfs_read(file, &cloak_time, sizeof(cloak_time));
	vfs_read(file, &uncloak_time, sizeof(uncloak_time));
	vfs_read(file, &cloak_rate, sizeof(cloak_rate));
	class_128f48::restore_user_state(file);
}

void monst_gloppoid3_e::vf_205()
{
	float now = server->loc_time;
	cloak_time += now;
	uncloak_time += now;
	class_128f48::vf_205();
}
