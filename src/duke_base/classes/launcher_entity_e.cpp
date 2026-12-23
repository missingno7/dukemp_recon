// Names: see the header.
#include "game/weapon_states.h"
#include "game/gen/launcher_entity_e.h"
#include "game/gen/class_137378.h"
#include <string.h>
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_launcher_entity = "launcher_entity";

static const bool def_all_at_once = false;
static vec3_t def_position_value(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation_value(0.0f, 0.0f, 0.0f);

evalue_def_t launcher_entity_e::evd_position = { &object_e::evd_useable, "position", 0, &def_position_value, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(launcher_entity_e, mass.r_position), -1, -1, 0, ME_POINT, 0 };
evalue_def_t launcher_entity_e::evd_rotation = { &launcher_entity_e::evd_position, "rotation", 0, &def_rotation_value, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(launcher_entity_e, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t launcher_entity_e::evd_launch_list = { &launcher_entity_e::evd_rotation, "launch_list", 0, "", ET_STRING, 0x2, sizeof(dstring_t), 1, offsetof(launcher_entity_e, launch_list), -1, offsetof(launcher_entity_e, launch_list_count), 0, ME_DSTRING, 0 };
evalue_def_t launcher_entity_e::evd_all_at_once = { &launcher_entity_e::evd_launch_list, "all_at_once", 0, &def_all_at_once, ET_BOOL, 0x0, 1, -1, offsetof(launcher_entity_e, all_at_once), -1, -1, 0, ME_BOOL, 0 };

launcher_entity_e::launcher_entity_e()
{
	type |= 0x200000;
	launch_list = 0;
	entities = 0;
	launch_list_count = 0;
	speed = 100.0f;
	all_at_once = false;
	direction.set(0.0f, 0.0f, 0.0f);
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
}

launcher_entity_e::~launcher_entity_e()
{
}

void launcher_entity_e::init()
{
	object_e::init();
	active.send(sid, uid, 0);
	ypr_2_cartes(&direction, mass.c_rotation);
	direction = direction.normalize();
	entities = (entity_t **)mem_sys_alloc(launch_list_count * sizeof(entity_t *));
	memset(entities, 0, launch_list_count * sizeof(entity_t *));
	for (int i = 0; i < launch_list_count; i++) {
		spawn_search("s=%d?t=%d?n=%s", sid, 1, launch_list[i].get_text());
		entity_t *entity = spawn_search_get();
		if (entity)
			entities[i] = entity;
		spawn_search_stop();
	}
}

void launcher_entity_e::destroy()
{
	entity_t::destroy();
	mem_sys_free(entities);
}

void launcher_entity_e::handler()
{
	if (active.changed) {
		if (active.value) {
			sub_afa50();
			active.value = 0;
		}
		active.reset();
	}
}

void launcher_entity_e::sub_afa50()
{
	object_e *launched = 0;
	for (int i = 0; i < launch_list_count; i++) {
		object_e *entity = (object_e *)entities[i];
		if (entity) {
			entity->mass.r_position = mass.r_position;
			if (entity->type & 2 && entity->type_user & 4)
				((actor_mover_e *)entity)->apply_acceleration(direction * speed);
			if (entity->type & 2 && entity->type_user & 0x10)
				((class_137378 *)entity)->vf_134(mass.r_position, mass.c_rotation);
			launched = entity;
		}
		entities[i] = 0;
		if (launched && !all_at_once)
			break;
	}
}
