// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/juke_box_e_16add0.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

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
