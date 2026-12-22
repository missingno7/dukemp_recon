// Property records of hinged_door_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class hinged_door_e : public class_145ea0 { public: static evalue_def_t evd_open_speed, evd_close_speed, evd_open_angle, evd_start_open, evd_powered_mode, evd_activation, evd_auto_close_delay, evd_sound_on_open, evd_sound_on_close, evd_sound_runing, evd_min_sound_dist, evd_max_sound_dist, evd_direction; };

static const float def_open_speed = 20.0f;
static const float def_close_speed = 20.0f;
static const float def_open_angle = 0.0f;
static const bool def_powered_mode = false;
static const bool def_start_open = false;
static const float def_auto_close_delay = 0.0f;
static const float def_min_sound_dist = 10.0f;
static const float def_max_sound_dist = 50.0f;
static const int def_activation = 1;
static const int def_direction = 0;
static const char *enum_activation[] = { "pins_only", (const char *)0, "use key", (const char *)1, "touch", (const char *)2, 0 };
static const char *enum_direction[] = { "positive X axis", (const char *)0, "negative X axis", (const char *)1, "positive Y axis", (const char *)2, "negative Y axis", (const char *)3, "positive Z axis", (const char *)4, "negative Z axis", (const char *)5, 0 };

evalue_def_t hinged_door_e::evd_open_speed = { class_145ea0::last_evalue_def(), "open_speed", 0, &def_open_speed, ET_REAL, 0x0, 4, -1, 0xb14, -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_close_speed = { &hinged_door_e::evd_open_speed, "close_speed", 0, &def_close_speed, ET_REAL, 0x0, 4, -1, 0xb18, -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_open_angle = { &hinged_door_e::evd_close_speed, "open_angle", 0, &def_open_angle, ET_REAL, 0x0, 4, -1, 0xb10, -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_start_open = { &hinged_door_e::evd_open_angle, "start_open", 0, &def_start_open, ET_BOOL, 0x0, 1, -1, 0xb08, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t hinged_door_e::evd_powered_mode = { &hinged_door_e::evd_start_open, "powered_mode", 0, &def_powered_mode, ET_BOOL, 0x0, 1, -1, 0xb09, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t hinged_door_e::evd_activation = { &hinged_door_e::evd_powered_mode, "activation", 0, &def_activation, ET_ENUM, 0x0, sizeof(int), -1, 0xb0c, -1, -1, 0, ME_INT, (void *)enum_activation };
evalue_def_t hinged_door_e::evd_auto_close_delay = { &hinged_door_e::evd_activation, "auto_close_delay", 0, &def_auto_close_delay, ET_REAL, 0x0, 4, -1, 0xb1c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_sound_on_open = { &hinged_door_e::evd_auto_close_delay, "sound_on_open", 0, "", ET_SOUND, 0x0, 64, -1, 0xb2c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t hinged_door_e::evd_sound_on_close = { &hinged_door_e::evd_sound_on_open, "sound_on_close", 0, "", ET_SOUND, 0x0, 64, -1, 0xb6c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t hinged_door_e::evd_sound_runing = { &hinged_door_e::evd_sound_on_close, "sound_runing", 0, "", ET_SOUND, 0x0, 64, -1, 0xbac, -1, -1, 0, ME_STRING, 0 };
evalue_def_t hinged_door_e::evd_min_sound_dist = { &hinged_door_e::evd_sound_runing, "min_sound_dist", 0, &def_min_sound_dist, ET_REAL, 0x0, 4, -1, 0xb24, -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_max_sound_dist = { &hinged_door_e::evd_min_sound_dist, "max_sound_dist", 0, &def_max_sound_dist, ET_REAL, 0x0, 4, -1, 0xb28, -1, -1, 0, ME_REAL, 0 };
evalue_def_t hinged_door_e::evd_direction = { &hinged_door_e::evd_max_sound_dist, "direction", 0, &def_direction, ET_ENUM, 0x0, sizeof(int), -1, 0xb20, -1, -1, 0, ME_INT, (void *)enum_direction };
