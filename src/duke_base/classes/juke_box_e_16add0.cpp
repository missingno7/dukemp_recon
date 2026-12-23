// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/juke_box_e_16add0.h"
#include "game/game_process.h"
#include <stdlib.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_juke_box = "juke_box";	// read by register_classes (0xd7aa0)

static const bool def_start_active = true;
static const bool def_start_fresh = false;
static const float def_fade_in_time = 0.0f;
static const float def_fade_out_time = 0.0f;
static const bool def_pausable = false;

evalue_def_t juke_box_e_16add0::evd_start_active = { juke_box_e_178668::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(juke_box_e_16add0, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_16add0::evd_start_fresh = { &juke_box_e_16add0::evd_start_active, "start_fresh", 0, &def_start_fresh, ET_BOOL, 0x0, 1, -1, offsetof(juke_box_e_16add0, start_fresh), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_16add0::evd_fade_in_time = { &juke_box_e_16add0::evd_start_fresh, "fade_in_time", 0, &def_fade_in_time, ET_REAL, 0x0, 4, -1, offsetof(juke_box_e_16add0, fade_in_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t juke_box_e_16add0::evd_fade_out_time = { &juke_box_e_16add0::evd_fade_in_time, "fade_out_time", 0, &def_fade_out_time, ET_REAL, 0x0, 4, -1, offsetof(juke_box_e_16add0, fade_out_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t juke_box_e_16add0::evd_pausable = { &juke_box_e_16add0::evd_fade_out_time, "pausable", 0, &def_pausable, ET_BOOL, 0x0, 1, -1, offsetof(juke_box_e_16add0, pausable), -1, -1, 0, ME_BOOL, 0 };

juke_box_e_16add0::juke_box_e_16add0()
{
	type |= 0x200000;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	start_active = true;
	start_fresh = false;
	fade_in_time = def_fade_in_time;
	fade_out_time = def_fade_out_time;
	pausable = false;
}

juke_box_e_16add0::~juke_box_e_16add0()
{
}

void juke_box_e_16add0::init()
{
	full_volume = volume;
	volume = 0;
	waiting = 0;
	juke_box_e_178668::init();
	if (!start_active && start_fresh) {
		if (play_looped && loop_delay == 0.0f)
			music = snd_new(music_track[scheme], 14, server);
		else
			music = snd_new(music_track[scheme], 10, server);
		state = 0;
		waiting = music;
		music = 0;
	}
	active.receive(sid, uid, start_active);
}

void juke_box_e_16add0::handler()
{
	int target = full_volume;
	if (game_module->game->paused) {
		volume = 0;
		target = 0;
	}
	if (active.changed) {
		if (active.value && fade_in_time <= 0.0f)
			volume = target;
		else if (!active.value && fade_out_time <= 0.0f)
			volume = 0;
		fade_start = (float)server->loc_time;
		active.reset();
	}
	if (fade_in_time > 0.0f && active.value) {
		float full = (float)target;
		float level = ((float)server->loc_time - fade_start) / fade_in_time * full;
		volume = (int)__min(full, level);
	} else if (fade_out_time > 0.0f && !active.value) {
		float full = (float)target;
		float level = full - ((float)server->loc_time - fade_start) / fade_out_time * full;
		volume = (int)__max(0.0f, level);
	}
	if (music)
		snd_volume(music, volume * 0.01f);
	if (start_fresh) {
		if (active.value && waiting && !snd_playing(waiting) && volume > 0) {
			music = waiting;
			waiting = 0;
			snd_play(music);
		} else if (!active.value && music && snd_playing(music) && volume <= 0) {
			snd_stop(music);
			waiting = music;
			music = 0;
		}
	}
	juke_box_e_178668::handler();
}

void juke_box_e_16add0::system()
{
	if (pending_signal == SIG_term && waiting) {
		snd_delete(waiting);
		waiting = 0;
	}
	if (pausable && music) {
		if (server->state == PS_alive && active.value) {
			if (snd_paused(music))
				snd_resume(music);
		} else if (server->state != PS_alive) {
			if (!snd_paused(music) && snd_playing(music))
				snd_pause(music);
		}
	}
	juke_box_e_178668::system();
}

void juke_box_e_16add0::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &full_volume, 4);
}

void juke_box_e_16add0::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &full_volume, 4);
}
