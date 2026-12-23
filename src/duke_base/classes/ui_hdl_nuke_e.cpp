// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include "game/menu_command.h"
#include "game/gen/ui_hdl_nuke_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_model_e.h"
#include "game/gen/ui_light_e.h"
#include "game/gen/plain_light_e.h"
#include "game/game_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "p3/p3_asm.h"
#include "game/gen/game_module_t.h"

static const double forever = FLT_MAX;	// number of loops, name ours

ui_hdl_nuke_e::ui_hdl_nuke_e()
{
	nuke = 0;
	glass = 0;
	glass_break = 0;
	nuke_disperse = 0;
	nuke_merge = 0;
	nuke_idle = 0;
	glass_sound = 0;
	incoming_sound = 0;
	open_sound = 0;
	close_sound = 0;
	state_time = 0;
	state = 0;
	nuke_anim = 0;
	glass_anim = 0;
	started = false;
	light1_offset.set(0.0f, 0.0f, 0.0f);
	light2_offset.set(0.0f, 0.0f, 0.0f);
	wait_frames = 3;
}

ui_hdl_nuke_e::~ui_hdl_nuke_e()
{
}

void ui_hdl_nuke_e::handler()
{
	ui_handler_default_e::handler();
	ui_light_e *light1 = (ui_light_e *)window->vf_74(3);
	ui_light_e *light2 = (ui_light_e *)window->vf_74(4);
	if (glass_anim > 0 && glass && glass->field_1e4 && skmod_anim_finished(glass->field_1e4, glass_anim)) {
		glass->vf_77(false);
		glass_anim = 0;
	}
	if (state == 0 && wait_frames-- <= 0) {
		if (nuke) {
			state = 1;
			if (incoming_sound) {
				snd_play(incoming_sound);
			}
			end_position = nuke->parent_position;
			start_position = nuke->parent_position;
			start_position[2] *= 50.0f;
			if (nuke_anim) {
				skmod_remove_anim(nuke->field_1e4, nuke_anim);
			}
			nuke_anim = skmod_add_animation(nuke->field_1e4, nuke_idle);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 6, 0.0);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 8, 0.0);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 3, forever);
			if (light1 && light2) {
				light1_offset = light1->position - nuke->parent_position;
				light2_offset = light2->position - nuke->parent_position;
			}
			state_time = get_time();
		}
	} else if (state == 1) {
		nuke->vf_77(true);
		float time = (float)(server->loc_time - state_time);
		if (time > 1.5) {
			if (glass && !glass->is_visible() && (started || game_module->game->mode == 6)) {
				if (glass_sound) {
					snd_play(glass_sound);
				}
				if (glass && glass->field_1e4 && glass_break) {
					glass->vf_77(true);
					glass_anim = skmod_add_animation(glass->field_1e4, glass_break);
					skmod_set_anim_parm(glass->field_1e4, glass_anim, 6, 0.0);
					skmod_set_anim_parm(glass->field_1e4, glass_anim, 8, 0.0);
					skmod_set_anim_parm(glass->field_1e4, glass_anim, 3, 1.0);
				}
			}
			float t = (float)(get_time() - (state_time + 1.5)) * 4.0f;
			nuke->parent_position = end_position;
			nuke->parent_position[2] += (1.0f - (float)sin(t * 6.283185307f)) * 2.0f;
			if (server->loc_time - state_time > 1.75) {
				state = 2;
				nuke->parent_position = end_position;
				state_time = get_time();
			}
		} else {
			float t = time / 1.5f;
			vec3_lerp(&nuke->parent_position, &start_position, &end_position, (float)cos(t * 1.570796327f + 3.141592654f) + 1.0f);
		}
	} else if (state == 2) {
		if (server->loc_time - state_time > 3.0) {
			state = 4;
			if (open_sound) {
				snd_play(open_sound);
			}
			if (game_module->game->mode == 6) {
				game_module->game->sub_e5190();
			}
			if (nuke_anim) {
				skmod_remove_anim(nuke->field_1e4, nuke_anim);
			}
			nuke_anim = skmod_add_animation(nuke->field_1e4, nuke_disperse);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 6, 0.0);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 8, 0.0);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 3, 1.0);
		}
	} else if (state == 4) {
		if (skmod_anim_finished(nuke->field_1e4, nuke_anim)) {
			state = 5;
			if (glass) {
				glass->vf_77(false);
			}
			if (nuke) {
				nuke->vf_77(false);
			}
		}
	} else if (state == 5) {
	} else if (state == 6) {
		started = false;
		if (!game_module->game->field_568 && game_module->game->mode == 6 && cvar_get("g_demo") && atoi(cvar_get("g_demo")->value) > -1) {
			state = 7;
			if (close_sound) {
				snd_play(close_sound);
			}
			if (nuke_anim) {
				skmod_remove_anim(nuke->field_1e4, nuke_anim);
			}
			nuke_anim = skmod_add_animation(nuke->field_1e4, nuke_merge);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 6, 0.0);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 8, 0.0);
			skmod_set_anim_parm(nuke->field_1e4, nuke_anim, 3, 1.0);
			if (nuke) {
				nuke->vf_77(true);
			}
		}
	} else if (state == 7) {
		if (skmod_anim_finished(nuke->field_1e4, nuke_anim)) {
			state = 2;
			state_time = get_time();
			game_module->sub_e7170(1.0f, false, false);
		}
	}
	if (nuke && nuke->field_1e4) {
		nuke->rotation[2] += (float)server->loc_tdelta * 18.0f;
		if (light1 && light2) {
			matrix_t bone;
			vec3_t center;
			skmod_get_bone_transform(nuke->field_1e4, skmod_get_bone_index(nuke->field_1e4, "symbol_center"), &bone);
			mult_point_matrix(&center, &vec3_t(0.0f, 0.0f, 0.0f), &bone, 1, sizeof(vec3_t), sizeof(vec3_t));
			light1->light->mass.r_position = center + nuke->parent_position + light1_offset;
			light1->light->set_transforms_dirty();
			light2->light->mass.r_position = center + nuke->parent_position + light2_offset;
			light2->light->set_transforms_dirty();
		}
	}
}

void ui_hdl_nuke_e::close()
{
	state = 6;
}

void ui_hdl_nuke_e::stop()
{
	state = 5;
}

void ui_hdl_nuke_e::start()
{
	state = 0;
	started = true;
	ui_wshow(window, 0);
}

void ui_hdl_nuke_e::vf_70()
{
	ui_handler_default_e::vf_70();
	nuke = (ui_model_e *)window->vf_74(1);
	if (nuke) {
		nuke->vf_77(false);
	}
	glass = (ui_model_e *)window->vf_74(2);
	if (glass) {
		glass->vf_77(false);
	}
	state_time = get_time();
}

void ui_hdl_nuke_e::vf_68()
{
	ui_handler_default_e::vf_68();
	nuke_disperse = skmod_load_animation("ui/models/big_nuke_disperse.grn");
	nuke_merge = skmod_load_animation("ui/models/big_nuke_merge.grn");
	nuke_idle = skmod_load_animation("ui/models/big_nuke_idle.grn");
	incoming_sound = snd_new("sounds/ui/int_logo_incoming.ogg", 0, (entity_proc_t *)-1);
	open_sound = snd_new("sounds/ui/int_logo_open.ogg", 0, (entity_proc_t *)-1);
	close_sound = snd_new("sounds/ui/int_logo_close.ogg", 0, (entity_proc_t *)-1);
	glass_break = skmod_load_animation("ui/models/glass_break.grn");
	glass_sound = snd_new("sounds/ui/int_glass_break.ogg", 0, (entity_proc_t *)-1);
}

void ui_hdl_nuke_e::vf_69()
{
	ui_handler_default_e::vf_69();
	if (nuke_disperse) {
		skmod_unload_animation(nuke_disperse);
	}
	if (nuke_merge) {
		skmod_unload_animation(nuke_merge);
	}
	if (nuke_idle) {
		skmod_unload_animation(nuke_idle);
	}
	if (incoming_sound) {
		snd_delete(incoming_sound);
	}
	if (open_sound) {
		snd_delete(open_sound);
	}
	if (close_sound) {
		snd_delete(close_sound);
	}
	if (glass_break) {
		skmod_unload_animation(glass_break);
	}
	if (glass_sound) {
		snd_delete(glass_sound);
	}
}
