// Place where players start.
#define P3_API __declspec(dllexport)
#include "p3/p3_entities.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>

static const bool def_deathmatch = false;
static const bool def_cooperative = false;

evalue_def_t startpos_e::evd_deathmatch = {
	spawnpoint_e::last_evalue_def(), "deathmatch", 0, &def_deathmatch, ET_BOOL, 0, sizeof(bool), -1, offsetof(startpos_e, deathmatch), -1, -1, NULL,
	ME_BOOL, NULL
};

evalue_def_t startpos_e::evd_cooperative = {
	&evd_deathmatch, "cooperative", 0, &def_cooperative, ET_BOOL, 0, sizeof(bool), -1, offsetof(startpos_e, cooperative), -1, -1, NULL,
	ME_BOOL, NULL
};

startpos_e::startpos_e()
{
	type |= 0x400;
	deathmatch = false;
	cooperative = false;
}

evalue_def_t *startpos_e::get_evalue_root()
{
	return &evd_cooperative;
}

startpos_e::~startpos_e()
{
}
