// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/firework_e.h"
#include "p3/p3_collide.h"
#include <string.h>
#include "game/gen/actor_explo_e.h"
#include "game/gen/game_module_t.h"

const char *classname_firework = "firework";

firework_e::firework_e()
{
	storeable_state = false;
}

firework_e::~firework_e()
{
}

void firework_e::init()
{
	class_137378::init();
	vf_98(vec3_t(20.0f, 20.0f, 20.0f));
}

void firework_e::touch(colldesc_t *desc)
{
	if ((desc->entity->type & 2) && (desc->entity->type_user & 0x100))
		((class_137000 *)desc->entity)->vf_102(0, 10.0f, vec3_t(0.0f, 0.0f, 0.0f), 0, 0);
	sub_68c80();
}

void firework_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	sub_68c80();
}

void firework_e::sub_68c80()
{
	entity_t *entity = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (entity) {
		if (!strcmp("actor_explo", entity->get_classname())) {
			actor_explo_e *explo = (actor_explo_e *)entity;
			explo->vf_132("Sprite Explo1");
			explo->mass.r_position = mass.r_position;
		}
		entity->init();
	}
	if (!replicated)
		srv_kill(server, this);
}
