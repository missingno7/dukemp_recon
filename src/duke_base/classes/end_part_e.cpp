// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/end_part_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_process.h"
#include "game/gen/ui_hdl_part_end_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/actor_player_e.h"
#include "game/game_state.h"
#include "game/ai_server.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

const char *classname_end_part = "end_part";

static const float def_stats_delay = 2.0f;
static const float def_fade_time = 1.0f;

evalue_def_t end_part_e::evd_story_file = { &object_e::evd_useable, "story_file", 0, "", ET_FILE, 0x0, 64, -1, offsetof(end_part_e, story_file), -1, -1, 0, ME_STRING, (void *)".txt|/scripts/story/" };
evalue_def_t end_part_e::evd_stats_delay = { &end_part_e::evd_story_file, "stats_delay", 0, &def_stats_delay, ET_REAL, 0x0, 4, -1, offsetof(end_part_e, stats_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t end_part_e::evd_fade_time = { &end_part_e::evd_stats_delay, "fade_time", 0, &def_fade_time, ET_REAL, 0x0, 4, -1, offsetof(end_part_e, fade_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t end_part_e::evd_background_map = { &end_part_e::evd_fade_time, "background_map", 0, "", ET_STRING, 0x0, 4, -1, offsetof(end_part_e, background_map), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t end_part_e::evd_background_cam = { &end_part_e::evd_background_map, "background_cam", 0, "", ET_STRING, 0x0, 4, -1, offsetof(end_part_e, background_cam), -1, -1, 0, ME_DSTRING, 0 };

end_part_e::end_part_e()
{
	type_user |= 0x200000;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
	finished.assign(PA_output);
	finished.set_type(PT_logical);
	regp(&finished, "finished");
	story_file[0] = '\0';
	stats_delay = def_stats_delay;
	fade_time = def_fade_time;
	background_map.set("");
	background_cam.set("");
	background = 0;
	old_view = 0;
	fade_left = -1.0f;
	shown = false;
	have_pre_draw = 1;
}

end_part_e::~end_part_e()
{
}

void end_part_e::destroy()
{
	entity_t::destroy();
	if (background) {
		background->unlock();
		spawn_game_world_free(background);
	}
	ui_window_e *window = ui_wget("system_game2", "partend", 0);
	if (window && window->handler_entity)
		((ui_hdl_part_end_e *)window->handler_entity)->vf_83(this);
}

void end_part_e::sub_acef0()
{
	game_state_t *state = game_module->state;
	int part = 0;
	skmod_flush_models();
	game_module->sub_e6cf0(0)->unload_anim_sets(false);
	int episode = game_module->sub_e9240(server, &part, 0);
	if (!state->finished[state->difficulty][episode][part])
		state->results[state->difficulty][episode][part] = state->stats;
	else
		state->results[state->difficulty][episode][part].take_best(state->stats);
	state->finished[state->difficulty][episode][part] = true;
	int next_episode, next_part;
	state->get_next_part(&next_episode, &next_part, episode, part);
	if (next_episode > episode)
		state->stats.clear_results(1);
	else
		state->stats.clear_results(0);
	if (episode == 7 && part == 2) {
		strcpy(state->checkpoint_map, "e01p01_a01");
		state->checkpoint_name[0] = '\0';
		state->checkpoint_track = -1;
	}
	if (state->name[0])
		game_module->game->sub_e1930(0);
	state->stats.field_14a = true;
}

void end_part_e::handler()
{
	if (activate.value) {
		if (game_module->sub_e7060(server))
			game_module->sub_e7060(server)->field_ec0 = true;
		if (game_module->sub_e71b0() == 1.0f && !shown) {
			sub_ad290();
			game_module->sub_e7170(0.0f, false, false);
		} else if (fade_left >= 0.0f) {
			fade_left -= (float)server->loc_tdelta;
			game_module->sub_e7170(1.0f - __max(0.0f, fade_left) / fade_time, false, false);
		}
	}
	if (activate.changed) {
		activate.reset();
		if (activate.value) {
			actor_player_e *player = game_module->sub_e7060(0);
			if (player && player->field_b7c != 13)
				player->sub_775d0(0);
			fade_left = (1.0f - game_module->sub_e71b0()) * fade_time;
		} else {
			ui_window_e *view = ui_wget("screen", "game_view", 0);
			finished.send(sid, uid, 1);
			if (view)
				ui_wshow(view, 0);
			game_module->sub_e7d70();
			game_module->sub_e7170(0.0f, false, false);
		}
	}
}

void end_part_e::pre_draw()
{
	entity_t::pre_draw();
	if (!background && background_map.get_length() > 0 && stricmp(server->name, background_map.get_text())) {
		background = spawn_game_world_alloc(background_map.get_text());
		if (background) {
			background->lock();
			background->field_478_0 = 0;
			background->flags |= 2;
			background->flags |= 8;
			background->flags |= 4;
		} else {
			background_map.set("");
		}
	}
}

void end_part_e::sub_ad290()
{
	ui_window_e *view = ui_wget("screen", "game_view", 0);
	ui_window_e *window = ui_wget("system_game2", "partend", 0);
	game_module->sub_e7d00();
	game_module->game->sub_e52d0();
	if (background_cam.get_length()) {
		if (background)
			spawn_search("s=%d?t=%d?n=%s", background->sid, 1, background_cam.get_text());
		else
			spawn_search("s=%d?t=%d?n=%s", sid, 1, background_cam.get_text());
		entity_t *camera = spawn_search_get();
		if (camera) {
			if (wm_get_object(0) != camera)
				old_view = wm_get_object(0);
			game_module->game->sub_e55d0((object_e *)camera);
		}
		spawn_search_stop();
	}
	if (window && window->handler_entity) {
		ui_hdl_part_end_e *handler = (ui_hdl_part_end_e *)window->handler_entity;
		handler->end_part = this;
		handler->vf_81(&game_module->state->stats);
		handler->vf_82(stats_delay);
		handler->vf_80("");
		if (story_file && story_file[0]) {
			char *text = (char *)mem_sys_alloc(256);
			sprintf(text, "@@~%s@@", story_file);
			handler->vf_80(text);
			mem_sys_free(text);
		}
		ui_wshow(window, 0);
		if (view)
			ui_whide(view);
	} else {
		activate.send(sid, uid, 0);
	}
	sub_acef0();
	shown = true;
}
