// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/gen/player_give_e.h"
#include "game/gen/actor_player_e.h"
#include "game/game_state.h"
#include "game/give_types.h"
#include <string.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_player_give = "player_give";

extern const char **get_gun_type_enum();
extern const char **denum_index(void *);
static const char *enum_statistic[] = {
	"Health", (const char *)GIVE_HEALTH,
	"Ammo", (const char *)GIVE_AMMO,
	"Weapon", (const char *)GIVE_WEAPON,
	"Berserk", (const char *)GIVE_BERSERK,
	"Diffuse Bomb", (const char *)GIVE_BOMB,
	"Nuke", (const char *)GIVE_NUKE,
	"Key", (const char *)GIVE_KEY,
	"Forcefield", (const char *)GIVE_FORCEFIELD,
	"Jetpack", (const char *)GIVE_JETPACK,
	"Powerup", (const char *)GIVE_POWERUP,
	0
};
static const char *enum_index_none[] = { "[NA]", (const char *)0, 0 };
static const char *enum_index_ammo[] = { "Bullets", (const char *)0, "C5", (const char *)1, "Glopp", (const char *)2, 0 };
static const char *enum_index_keys[] = { "Blue", (const char *)0, "Yellow", (const char *)1, "Red", (const char *)2, 0 };

static int def_statistic = 1;
static int def_amount_easy = 1;
static int def_amount_normal = 1;
static int def_amount_hard = 1;
static int def_max_triggers = 10;
static int def_index = 0;

evalue_def_t player_give_e::evd_statistic = { &object_e::evd_useable, "statistic", 0, &def_statistic, ET_ENUM, 0x0, sizeof(int), -1, offsetof(player_give_e, statistic), -1, -1, 0, ME_INT, (void *)enum_statistic };
evalue_def_t player_give_e::evd_index = { &player_give_e::evd_statistic, "index", 0, &def_index, ET_DENUM, 0x0, 4, -1, offsetof(player_give_e, index), -1, -1, 0, ME_INT, (void *)denum_index };
evalue_def_t player_give_e::evd_amount_easy = { &player_give_e::evd_index, "amount_easy", 0, &def_amount_easy, ET_INT, 0x0, sizeof(int), -1, offsetof(player_give_e, amount_easy), -1, -1, 0, ME_INT, 0 };
evalue_def_t player_give_e::evd_amount_normal = { &player_give_e::evd_amount_easy, "amount_normal", 0, &def_amount_normal, ET_INT, 0x0, sizeof(int), -1, offsetof(player_give_e, amount_normal), -1, -1, 0, ME_INT, 0 };
evalue_def_t player_give_e::evd_amount_hard = { &player_give_e::evd_amount_normal, "amount_hard", 0, &def_amount_hard, ET_INT, 0x0, sizeof(int), -1, offsetof(player_give_e, amount_hard), -1, -1, 0, ME_INT, 0 };
evalue_def_t player_give_e::evd_max_triggers = { &player_give_e::evd_amount_hard, "max_triggers", 0, &def_max_triggers, ET_INT, 0x0, sizeof(int), -1, offsetof(player_give_e, max_triggers), -1, -1, 0, ME_INT, 0 };

player_give_e::player_give_e()
{
	type |= 0x200000;
	statistic = def_statistic;
	index = def_index;
	amount_easy = def_amount_easy;
	amount_normal = def_amount_normal;
	amount_hard = def_amount_hard;
	max_triggers = def_max_triggers;
	trigger.assign(PA_input);
	trigger.set_type(PT_logical);
	regp(&trigger, "trigger");
	triggers_left.assign(PA_output);
	triggers_left.set_type(PT_analog);
	regp(&triggers_left, "triggers_left");
}

player_give_e::~player_give_e()
{
}

void player_give_e::c_handler()
{
	actor_player_e *player = game_module->sub_e7060(0);
	entity_t::c_handler();
	if (trigger.changed) {
		trigger.reset();
		if (trigger.value && max_triggers > 0 && player) {
			switch (game_module->state->difficulty) {
			default:
				player->sub_792f0(statistic, index, amount_normal, true, true);
				break;
			case 2:
				player->sub_792f0(statistic, index, amount_hard, true, true);
				break;
			case 0:
				player->sub_792f0(statistic, index, amount_easy, true, true);
				break;
			}
			max_triggers--;
		}
		triggers_left.send(sid, uid, max_triggers);
	}
}

bool player_give_e::edit_val_changed(const char *name, int index, const char *old_value, const char *new_value)
{
	return strcmp(name, "statistic") == 0;
}

const char **denum_index(void *entity)
{
	player_give_e *give = (player_give_e *)entity;
	const char **names = enum_index_none;
	if (give->statistic == 2)
		names = enum_index_ammo;
	else if (give->statistic == 7)
		names = enum_index_keys;
	else if (give->statistic == 3)
		names = get_gun_type_enum();
	return names;
}
