// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/juke_box_e_178668.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include <stddef.h>

static const int def_volume = 100;
static const bool def_play_looped = false;
static const float def_loop_delay = 0.0f;

evalue_def_t juke_box_e_178668::evd_music_track = { &entity_t::evd_run_visible, "music_track", 0, "", ET_MUSIC, 0x0, 64, 4, 0xe8, -1, 0x40f4, 0, ME_STRING, 0 };
evalue_def_t juke_box_e_178668::evd_volume = { &juke_box_e_178668::evd_music_track, "volume", 0, &def_volume, ET_INT, 0x0, sizeof(int), -1, offsetof(juke_box_e_178668, volume), -1, -1, 0, ME_INT, 0 };
evalue_def_t juke_box_e_178668::evd_play_looped = { &juke_box_e_178668::evd_volume, "play_looped", 0, &def_play_looped, ET_BOOL, 0x0, 1, -1, offsetof(juke_box_e_178668, play_looped), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_178668::evd_loop_delay = { &juke_box_e_178668::evd_play_looped, "loop_delay", 0, &def_loop_delay, ET_REAL, 0x0, 4, -1, offsetof(juke_box_e_178668, loop_delay), -1, -1, 0, ME_REAL, 0 };

enum {	// juke_box_e_178668::state, names ours
	JUKE_NEW = -1,
	JUKE_WAITING,
	JUKE_PLAYING
};

juke_box_e_178668::juke_box_e_178668()
{
	music_track_count = 0;
	for (int i = 0; i < 4; i++)
		music_track[i][0] = '\0';
	type |= 0x800;
	volume = def_volume;
	play_looped = def_play_looped;
	loop_delay = 0.0f;
	scheme = 0;
	state = JUKE_NEW;
	music = 0;
}

evalue_def_t *juke_box_e_178668::get_evalue_root()
{
	return &evd_loop_delay;
}

const char *juke_box_e_178668::get_classname()
{
	return "juke_box";
}

juke_box_e_178668::~juke_box_e_178668()
{
}

void juke_box_e_178668::handler()
{
	float dt = (float)server->loc_tdelta;
	int new_scheme = v_atoi(cvar_get("s_music_scheme")->get_value());

	if (new_scheme != scheme) {
		if (music) {
			snd_delete(music);
			music = 0;
		}
		scheme = new_scheme;
		state = JUKE_NEW;
	}
	if (state == JUKE_NEW) {
		if (music_track[scheme][0]) {
			if (play_looped && loop_delay == 0.0f)
				music = snd_new(music_track[scheme], 14, server);
			else
				music = snd_new(music_track[scheme], 10, server);
			if (music) {
				snd_volume(music, volume * 0.01f);
				snd_play(music);
				state = JUKE_PLAYING;
			}
		}
	} else if (music) {
		if (state == JUKE_PLAYING && play_looped && !snd_playing(music)) {
			state = JUKE_WAITING;
			waited = 0.0f;
		}
		if (state == JUKE_WAITING) {
			waited += dt;
			if (waited >= loop_delay) {
				if (play_looped) {
					snd_play(music);
					state = JUKE_PLAYING;
				} else {
					snd_delete(music);
					music = 0;
					state = JUKE_NEW;
				}
			}
		}
	}
}

void juke_box_e_178668::init()
{
	entity_t::init();
	state = JUKE_NEW;
	scheme = v_atoi(cvar_get("s_music_scheme")->get_value());
}

void juke_box_e_178668::system()
{
	if (pending_signal == SIG_term && music) {
		snd_delete(music);
		music = 0;
	}
	entity_t::system();
}
