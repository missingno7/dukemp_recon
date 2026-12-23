// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/voice_over_e.h"
#include "game/game_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_voice_over = "voice_over";

static const char *enum_character[] = { "Player", (const char *)0, "Other", (const char *)1, 0 };
static float def_subtitle_time = 5.0f;
static bool def_force = true;
static float def_delay = 0.0f;
static int def_character = 0;
static bool def_bad_language = false;

evalue_def_t voice_over_e::evd_sound = { &object_e::evd_useable, "sound", 0, "", ET_FILE, 0x0, 64, -1, offsetof(voice_over_e, sound), -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t voice_over_e::evd_delay = { &voice_over_e::evd_sound, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(voice_over_e, delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t voice_over_e::evd_subtitle = { &voice_over_e::evd_delay, "subtitle", 0, "", ET_STRING, 0x0, 4, -1, offsetof(voice_over_e, subtitle), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t voice_over_e::evd_subtitle_time = { &voice_over_e::evd_subtitle, "subtitle_time", 0, &def_subtitle_time, ET_REAL, 0x0, 4, -1, offsetof(voice_over_e, subtitle_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t voice_over_e::evd_force = { &voice_over_e::evd_subtitle_time, "force", 0, &def_force, ET_BOOL, 0x0, 1, -1, offsetof(voice_over_e, force), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t voice_over_e::evd_character = { &voice_over_e::evd_force, "character", 0, &def_character, ET_ENUM, 0x0, sizeof(int), -1, offsetof(voice_over_e, character), -1, -1, 0, ME_INT, (void *)enum_character };
evalue_def_t voice_over_e::evd_bad_language = { &voice_over_e::evd_character, "bad_language", 0, &def_bad_language, ET_BOOL, 0x0, 1, -1, offsetof(voice_over_e, bad_language), -1, -1, 0, ME_BOOL, 0 };

voice_over_e::voice_over_e()
{
	type |= 0x200000;
	sound[0] = 0;
	delay = def_delay;
	subtitle_time = def_subtitle_time;
	force = def_force;
	character = def_character;
	bad_language = def_bad_language;
	play.assign(PA_input);
	play.set_type(PT_logical);
	regp(&play, "play");
	element = 0;
}

voice_over_e::~voice_over_e()
{
}

void voice_over_e::init()
{
	object_e::init();
	if (character > 0)
		element = snd_new(sound, 8, (entity_proc_t *)-1);
}

void voice_over_e::destroy()
{
	entity_t::destroy();
	if (element) {
		snd_delete(element);
	}
	element = 0;
}

void voice_over_e::handler()
{
	object_e::handler();
	if (play.changed && play.value) {
		play.reset();
		if (bad_language && !v_atoi(cvar_get("g_gore")->value))
			return;
		actor_player_e *player;
		if (character == 0 && (player = game_module->sub_e7060(0)) != 0)
			player->sub_77fb0(sound, delay, true, force);
		else if (element)
			snd_play(element);
		if (subtitle.get_length() > 0)
			game_module->game->sub_e52a0(subtitle.get_text(), subtitle_time, false);
	}
}
