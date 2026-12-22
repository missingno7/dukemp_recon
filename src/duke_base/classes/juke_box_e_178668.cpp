// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/juke_box_e_178668.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_volume = 100;
static const bool def_play_looped = false;
static const float def_loop_delay = 0.0f;

evalue_def_t juke_box_e_178668::evd_music_track = { &entity_t::evd_run_visible, "music_track", 0, "", ET_MUSIC, 0x0, 64, 4, 0xe8, -1, 0x40f4, 0, ME_STRING, 0 };
evalue_def_t juke_box_e_178668::evd_volume = { &juke_box_e_178668::evd_music_track, "volume", 0, &def_volume, ET_INT, 0x0, sizeof(int), -1, offsetof(juke_box_e_178668, volume), -1, -1, 0, ME_INT, 0 };
evalue_def_t juke_box_e_178668::evd_play_looped = { &juke_box_e_178668::evd_volume, "play_looped", 0, &def_play_looped, ET_BOOL, 0x0, 1, -1, offsetof(juke_box_e_178668, play_looped), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_178668::evd_loop_delay = { &juke_box_e_178668::evd_play_looped, "loop_delay", 0, &def_loop_delay, ET_REAL, 0x0, 4, -1, offsetof(juke_box_e_178668, loop_delay), -1, -1, 0, ME_REAL, 0 };

juke_box_e_178668::~juke_box_e_178668()
{
}

void juke_box_e_178668::system()
{
	if (pending_signal == SIG_term && field_e4) {
		snd_delete(field_e4);
		field_e4 = 0;
	}
	entity_t::system();
}
