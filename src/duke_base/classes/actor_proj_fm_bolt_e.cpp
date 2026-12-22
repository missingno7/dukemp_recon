// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_fm_bolt_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_fm_bolt = "actor_proj_fm_bolt";

void actor_proj_fm_bolt_e::c_handler()
{
	class_12da78::c_handler();
}

void actor_proj_fm_bolt_e::store_user_state(void *a1)
{
	int v1 = 1;
	class_12d858::store_user_state(a1);
	vfs_write(a1, &v1, 4);
}

void actor_proj_fm_bolt_e::restore_user_state(void *a1)
{
	class_12d858::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
}

void actor_proj_fm_bolt_e::physics()
{
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	int v1 = sub_39920();
	if (v1) {
		mass.stop_matcher.deny_ptr((entity_base_t *)v1);
		mass.coll_matcher.deny_ptr((entity_base_t *)v1);
	}
}
