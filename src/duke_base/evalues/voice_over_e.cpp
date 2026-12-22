// Property records of voice_over_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class voice_over_e : public object_e { public: static evalue_def_t evd_sound, evd_delay, evd_subtitle, evd_subtitle_time, evd_force, evd_character, evd_bad_language; };

static const char *enum_character[] = { "Player", (const char *)0, "Other", (const char *)1, 0 };
static float def_subtitle_time = 5.0f;
static bool def_force = true;
static float def_delay = 0.0f;
static int def_character = 0;
static bool def_bad_language = false;

evalue_def_t voice_over_e::evd_sound = { object_e::last_evalue_def(), "sound", 0, "", ET_FILE, 0x0, 64, -1, 0xa14, -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t voice_over_e::evd_delay = { &voice_over_e::evd_sound, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, 0xa54, -1, -1, 0, ME_REAL, 0 };
evalue_def_t voice_over_e::evd_subtitle = { &voice_over_e::evd_delay, "subtitle", 0, "", ET_STRING, 0x0, 4, -1, 0xa58, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t voice_over_e::evd_subtitle_time = { &voice_over_e::evd_subtitle, "subtitle_time", 0, &def_subtitle_time, ET_REAL, 0x0, 4, -1, 0xa5c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t voice_over_e::evd_force = { &voice_over_e::evd_subtitle_time, "force", 0, &def_force, ET_BOOL, 0x0, 1, -1, 0xa60, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t voice_over_e::evd_character = { &voice_over_e::evd_force, "character", 0, &def_character, ET_ENUM, 0x0, sizeof(int), -1, 0xa64, -1, -1, 0, ME_INT, (void *)enum_character };
evalue_def_t voice_over_e::evd_bad_language = { &voice_over_e::evd_character, "bad_language", 0, &def_bad_language, ET_BOOL, 0x0, 1, -1, 0xa68, -1, -1, 0, ME_BOOL, 0 };
