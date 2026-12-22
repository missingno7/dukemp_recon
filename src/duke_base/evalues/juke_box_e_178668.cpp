// Property records of juke_box_e_178668. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class juke_box_e_178668 : public entity_t { public: static evalue_def_t evd_music_track, evd_volume, evd_play_looped, evd_loop_delay; };

static const int def_volume = 100;
static const bool def_play_looped = false;
static const float def_loop_delay = 0.0f;

evalue_def_t juke_box_e_178668::evd_music_track = { entity_t::last_evalue_def(), "music_track", 0, "", ET_MUSIC, 0x0, 64, 4, 0xe8, -1, 0x40f4, 0, ME_STRING, 0 };
evalue_def_t juke_box_e_178668::evd_volume = { &juke_box_e_178668::evd_music_track, "volume", 0, &def_volume, ET_INT, 0x0, sizeof(int), -1, 0x40e8, -1, -1, 0, ME_INT, 0 };
evalue_def_t juke_box_e_178668::evd_play_looped = { &juke_box_e_178668::evd_volume, "play_looped", 0, &def_play_looped, ET_BOOL, 0x0, 1, -1, 0x40ec, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t juke_box_e_178668::evd_loop_delay = { &juke_box_e_178668::evd_play_looped, "loop_delay", 0, &def_loop_delay, ET_REAL, 0x0, 4, -1, 0x40f0, -1, -1, 0, ME_REAL, 0 };
