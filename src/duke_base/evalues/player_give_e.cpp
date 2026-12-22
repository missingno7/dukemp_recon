// Property records of player_give_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class player_give_e : public object_e { public: static evalue_def_t evd_statistic, evd_index, evd_amount_easy, evd_amount_normal, evd_amount_hard, evd_max_triggers; };

extern const char **denum_index(void *);
static const char *enum_statistic[] = { "Health", (const char *)0, 0 };
static int def_statistic = 1;
static int def_amount_easy = 1;
static int def_amount_normal = 1;
static int def_amount_hard = 1;
static int def_max_triggers = 10;
static int def_index = 0;

evalue_def_t player_give_e::evd_statistic = { object_e::last_evalue_def(), "statistic", 0, &def_statistic, ET_ENUM, 0x0, sizeof(int), -1, 0xa14, -1, -1, 0, ME_INT, (void *)enum_statistic };
evalue_def_t player_give_e::evd_index = { &player_give_e::evd_statistic, "index", 0, &def_index, ET_DENUM, 0x0, 4, -1, 0xa18, -1, -1, 0, ME_INT, (void *)denum_index };
evalue_def_t player_give_e::evd_amount_easy = { &player_give_e::evd_index, "amount_easy", 0, &def_amount_easy, ET_INT, 0x0, sizeof(int), -1, 0xa1c, -1, -1, 0, ME_INT, 0 };
evalue_def_t player_give_e::evd_amount_normal = { &player_give_e::evd_amount_easy, "amount_normal", 0, &def_amount_normal, ET_INT, 0x0, sizeof(int), -1, 0xa20, -1, -1, 0, ME_INT, 0 };
evalue_def_t player_give_e::evd_amount_hard = { &player_give_e::evd_amount_normal, "amount_hard", 0, &def_amount_hard, ET_INT, 0x0, sizeof(int), -1, 0xa24, -1, -1, 0, ME_INT, 0 };
evalue_def_t player_give_e::evd_max_triggers = { &player_give_e::evd_amount_hard, "max_triggers", 0, &def_max_triggers, ET_INT, 0x0, sizeof(int), -1, 0xa28, -1, -1, 0, ME_INT, 0 };
