// Property records of area_switch_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_switch_e : public class_1379c8 { public: static evalue_def_t evd_switch_type, evd_on_value, evd_off_value, evd_start_on, evd_hint_arrow, evd_sound_on, evd_sound_off, evd_sound_type, evd_animation_type, evd_trigger_type; };

static const char *enum_switch_type[] = { "Manual Buzzer", (const char *)0, "Manual Toggle", (const char *)1, "Manual Trigger Once", (const char *)2, "Manual Trigger Always", (const char *)3, "Auto Buzzer", (const char *)4, "Auto Toggle", (const char *)5, "Auto Trigger Once", (const char *)6, "Auto Trigger Always", (const char *)7, 0 };
static const char *enum_sound_type[] = { "On/Off", (const char *)0, "Quiet", (const char *)1, 0 };
static const char *enum_animation_type[] = { "Punch", (const char *)0, "Lever", (const char *)1, 0 };
static const char *enum_trigger_type[] = { "All (auto)", (const char *)0, "Player", (const char *)1, "Monsters (auto)", (const char *)2, "Obstacles (auto)", (const char *)3, 0 };
static int def_switch_type = 1;
static int def_trigger_type = 1;
static int def_on_value = 1;
static bool def_hint_arrow = true;
static int def_sound_type = 0;
static int def_animation_type = 0;
static int def_off_value = 0;
static bool def_start_on = false;

evalue_def_t area_switch_e::evd_switch_type = { class_1379c8::last_evalue_def(), "switch_type", 0, &def_switch_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb7c, -1, -1, 0, ME_INT, (void *)enum_switch_type };
evalue_def_t area_switch_e::evd_on_value = { &area_switch_e::evd_switch_type, "on_value", 0, &def_on_value, ET_INT, 0x0, sizeof(int), -1, 0xb8c, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_switch_e::evd_off_value = { &area_switch_e::evd_on_value, "off_value", 0, &def_off_value, ET_INT, 0x0, sizeof(int), -1, 0xb90, -1, -1, 0, ME_INT, 0 };
evalue_def_t area_switch_e::evd_start_on = { &area_switch_e::evd_off_value, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xb88, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_switch_e::evd_hint_arrow = { &area_switch_e::evd_start_on, "hint_arrow", 0, &def_hint_arrow, ET_BOOL, 0x0, 1, -1, 0xb89, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_switch_e::evd_sound_on = { &area_switch_e::evd_hint_arrow, "sound_on", 0, "", ET_SOUND, 0x0, 64, -1, 0xaf5, -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_switch_e::evd_sound_off = { &area_switch_e::evd_sound_on, "sound_off", 0, "", ET_SOUND, 0x0, 64, -1, 0xb35, -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_switch_e::evd_sound_type = { &area_switch_e::evd_sound_off, "sound_type", 0, &def_sound_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb78, -1, -1, 0, ME_INT, (void *)enum_sound_type };
evalue_def_t area_switch_e::evd_animation_type = { &area_switch_e::evd_sound_type, "animation_type", 0, &def_animation_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb80, -1, -1, 0, ME_INT, (void *)enum_animation_type };
evalue_def_t area_switch_e::evd_trigger_type = { &area_switch_e::evd_animation_type, "trigger_type", 0, &def_trigger_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb84, -1, -1, 0, ME_INT, (void *)enum_trigger_type };
