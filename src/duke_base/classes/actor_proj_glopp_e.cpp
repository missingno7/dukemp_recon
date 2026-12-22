// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_actor_proj_glopp = "actor_proj_glopp";

static int def_type = 0;
static bool def_silent = false;
static int def_replicate = 0;

evalue_def_t actor_proj_glopp_e::evd_type = { actor_model_e::last_evalue_def(), "type", 0, &def_type, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_proj_glopp_e, type), -1, -1, 0, ME_INT, 0 };
evalue_def_t actor_proj_glopp_e::evd_silent = { &actor_proj_glopp_e::evd_type, "silent", 0, &def_silent, ET_BOOL, 0x0, 1, -1, offsetof(actor_proj_glopp_e, silent), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_proj_glopp_e::evd_replicate = { &actor_proj_glopp_e::evd_silent, "replicate", 0, &def_replicate, ET_INT, 0x0, sizeof(int), -1, offsetof(actor_proj_glopp_e, replicate), -1, -1, 0, ME_INT, 0 };

void actor_proj_glopp_e::store_user_state(void *a1)
{
	int v1 = 1;
	class_12d858::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_c70, 4);
	if (field_c70) {
		vfs_write(a1, field_c70, 136);
	}
}
