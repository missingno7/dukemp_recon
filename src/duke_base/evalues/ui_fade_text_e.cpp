// Property records of ui_fade_text_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_text_e { public: static evalue_def_t evd_text; static evalue_def_t *last_evalue_def() { return &evd_text; } };
class ui_fade_text_e : public ui_text_e { public: static evalue_def_t evd_time, evd_delay, evd_move_x, evd_move_y, evd_fade_text, evd_font, evd_color, evd_scale; };

static const float def_time = 2.0f;
static const float def_delay = 0.0f;
static const float def_scale = 1.0f;
static const int def_move_x = 0;
static const int def_move_y = 20;

evalue_def_t ui_fade_text_e::evd_time = { ui_text_e::last_evalue_def(), "time", 0, &def_time, ET_REAL, 0x0, 4, -1, 0x22c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t ui_fade_text_e::evd_delay = { &ui_fade_text_e::evd_time, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, 0x230, -1, -1, 0, ME_REAL, 0 };
evalue_def_t ui_fade_text_e::evd_move_x = { &ui_fade_text_e::evd_delay, "move_x", 0, &def_move_x, ET_INT, 0x0, sizeof(int), -1, 0x238, -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_fade_text_e::evd_move_y = { &ui_fade_text_e::evd_move_x, "move_y", 0, &def_move_y, ET_INT, 0x0, sizeof(int), -1, 0x23c, -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_fade_text_e::evd_fade_text = { &ui_fade_text_e::evd_move_y, "fade_text", 0, "", ET_STRING, 0x0, 256, -1, 0x240, -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_fade_text_e::evd_font = { &ui_fade_text_e::evd_fade_text, "font", 0, "", ET_STRING, 0x0, 64, -1, 0x340, -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_fade_text_e::evd_color = { &ui_fade_text_e::evd_font, "color", 0, "", ET_STRING, 0x0, 7, -1, 0x380, -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_fade_text_e::evd_scale = { &ui_fade_text_e::evd_color, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, 0x234, -1, -1, 0, ME_REAL, 0 };
