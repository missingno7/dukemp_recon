// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/area_teleport_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_teleffect_e.h"
#include "game/api.h"
#include <stddef.h>
#include <string.h>

const char *classname_area_teleport = "area_teleport";

static const char *enum_effect_type[] = { "Normal", (const char *)0, "None", (const char *)1, 0 };
static const char *enum_fade_style[] = { "Normal", (const char *)0, "Slow", (const char *)1, "None", (const char *)2, 0 };
static const float fade_times[] = { 0.2f, 2.0f, 0.0f };
static int def_start_on = 1;
static int def_effect_type = 1;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static float def_delay = 0.0f;
static int def_fade_style = 0;

evalue_def_t area_teleport_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t area_teleport_e::evd_target = { &area_teleport_e::evd_rotation, "target", 0, "", ET_STRING, 0x0, 32, -1, offsetof(area_teleport_e, target), -1, -1, 0, ME_STRING, 0 };
evalue_def_t area_teleport_e::evd_start_on = { &area_teleport_e::evd_target, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(area_teleport_e, start_on), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t area_teleport_e::evd_effect_type = { &area_teleport_e::evd_start_on, "effect_type", 0, &def_effect_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_teleport_e, effect_type), -1, -1, 0, ME_INT, (void *)enum_effect_type };
evalue_def_t area_teleport_e::evd_fade_style = { &area_teleport_e::evd_effect_type, "fade_style", 0, &def_fade_style, ET_ENUM, 0x0, sizeof(int), -1, offsetof(area_teleport_e, fade_style), -1, -1, 0, ME_INT, (void *)enum_fade_style };
evalue_def_t area_teleport_e::evd_delay = { &area_teleport_e::evd_fade_style, "delay", 0, &def_delay, ET_REAL, 0x0, 4, -1, offsetof(area_teleport_e, delay), -1, -1, 0, ME_REAL, 0 };

area_teleport_e::area_teleport_e()
{
	type_user |= 0x80;
	teleport_on.assign(PA_input);
	teleport_on.set_type(PT_logical);
	regp(&teleport_on, "teleport_on");
	force_trigger.assign(PA_input);
	force_trigger.set_type(PT_logical);
	regp(&force_trigger, "force_trigger");
	on_depart.assign(PA_output);
	on_depart.set_type(PT_logical);
	regp(&on_depart, "on_depart");
	on_arrive.assign(PA_output);
	on_arrive.set_type(PT_logical);
	regp(&on_arrive, "on_arrive");
	users.init_mm(4, &mm);
	field_d2c = 0;
	field_d30 = 0;
	strcpy(target, "");
	start_on = def_start_on != 0;
	field_d38 = 0;
	field_d3c = 0.0f;
	delay = def_delay;
	field_d70 = 0.0f;
	field_d6c = false;
	effect_type = def_effect_type;
	fade_style = def_fade_style;
	field_d68 = 0;
	vf_112();
	field_d34 = 0;
}

area_teleport_e::~area_teleport_e()
{
	while (users.get_count())
		users.remove_first();
}

void area_teleport_e::init()
{
	area_waypoint_e::init();
	spawn_search("s=%d?t=%d?Y=%d?n=%s", sid, 0x20, 0x80, target);
	field_d2c = (area_teleport_e *)spawn_search_get();
	spawn_search_stop();
	teleport_on.send(sid, uid, start_on);
	force_trigger.receive(sid, uid, 0);
	if (!field_d2c)
		error("target not found: %s", target);
}

void area_teleport_e::destroy()
{
	entity_t::destroy();
}

void area_teleport_e::vf_111(actor_player_e *player)
{
	int inside = vf_110(player);
	int was_inside = users.find_ptr_try(player, 0) != 0;
	if (inside) {
		if (!was_inside)
			users.append(player);
	} else if (users.find_ptr_try(player, 0)) {
		users.remove_pos(users.find_ptr(player, 0));
	}
	if (area_active.value && inside) {
		if (!was_inside && effect_type == 1)
			sub_9d6e0(player);
		else if (force_trigger.value && effect_type == 0 && (player->type_user & 0x100))
			player->sub_7f2f0(this);
	}
}

void area_teleport_e::sub_9d6e0(actor_player_e *player)
{
	if (!field_d30 && teleport_on.value && field_d2c) {
		field_d68 = 1;
		field_d38 = 1;
		field_d30 = player;
		field_d3c = 0.0f;
		if (effect_type == 0) {
			if (!field_d34) {
				field_d34 = (actor_teleffect_e *)game_module->sub_e9120(server, classname_actor_teleffect, 0);
				field_d34->init();
			}
			field_d34->mass.r_position = field_d30->mass.r_position;
			field_d34->mass.c_rotation = field_d30->mass.c_rotation;
			field_d34->set_transforms_dirty();
			field_d6c = false;
			if (field_d30->type_user & 2)
				field_d34->sub_748a0(field_d30->model_inst, 0);
		} else {
			if ((player->type & 2) && (player->type_user & 0x100))
				player->sub_775d0(0);
			field_d6c = true;
		}
		field_d70 = server->loc_time;
	} else if (!teleport_on.value) {
		player->vf_102(0, 1000.0f, vec3_t(0.0f, 0.0f, 0.0f), this, this);
	}
}

void area_teleport_e::sub_9d890()
{
	if (field_d30 && field_d2c) {
		field_d2c->users.append(field_d30);
		if ((field_d30->type & 2) && (field_d30->type_user & 0x10))
			field_d30->vf_134(field_d2c->get_world_pos(), field_d2c->mass.c_rotation);
		else
			field_d30->mass.r_position = field_d2c->mass.r_position;
		if ((field_d30->type & 2) && (field_d30->type_user & 0x100))
			vf_113(field_d30, field_d2c, true);
		field_d2c->on_arrive.send(sid, uid, 1);
		on_depart.send(sid, uid, 1);
	}
}

void area_teleport_e::c_handler()
{
	float value = server->loc_tdelta;
	area_waypoint_e::c_handler();
	if (field_d30 && field_d68 == 1 && field_d38 == -1 && field_d3c <= 0.0f) {
		sub_9d890();
		field_d70 = server->loc_time;
		field_d3c = 0.01f;
		if (field_d34 && (field_d30->type_user & 2)) {
			field_d34->mass.r_position = field_d30->mass.r_position;
			field_d34->mass.c_rotation = field_d30->mass.c_rotation;
			field_d34->set_transforms_dirty();
			field_d34->sub_748a0(field_d30->model_inst, 1);
		}
		field_d68 = 2;
	} else if (field_d30 && field_d68 == 2 && (!field_d34 || field_d34->sub_749b0())) {
		if ((field_d30->type & 2) && (field_d30->type_user & 0x100)) {
			field_d30->sub_775d0(3);
			field_d30->sub_77610(0);
		}
		field_d30 = 0;
		field_d68 = 0;
	}
	if (field_d6c) {
		if (fade_times[fade_style] > 0.0f) {
			if (field_d3c <= 0.0f && field_d38 != 0) {
				if (field_d38 > 0) {
					value = ((float)server->loc_time - field_d70) / fade_times[fade_style];
					if (game_module->sub_e71b0() >= 1.0f) {
						field_d3c = delay;
						field_d38 = -1;
					}
				} else {
					value = (fade_times[fade_style] - ((float)server->loc_time - field_d70)) / fade_times[fade_style];
					if (game_module->sub_e71b0() <= 0.0f)
						field_d38 = 0;
				}
				game_module->sub_e7170(value, false, false);
			} else if (field_d3c > 0.0f) {
				field_d3c = V_MAX(0.0f, field_d3c - value);
				field_d70 = server->loc_time;
			}
		} else {
			field_d3c = 0.0f;
			field_d38 = field_d38 > 0 ? -1 : 0;
		}
	} else if (field_d34 && field_d34->sub_749b0()) {
		field_d6c = true;
		field_d70 = server->loc_time;
	}
}

void area_teleport_e::store_user_state(void *file)
{
	int version = 1;
	int id = 0;
	area_waypoint_e::store_user_state(file);
	vfs_write(file, &version, 4);
	for (vptrlist_t::node_t *node = users.get_first(); node; node = node->next) {
		id = ((entity_t *)node->ptr)->uid;
		vfs_write(file, &id, 4);
	}
	id = -2;
	vfs_write(file, &id, 4);
}

void area_teleport_e::restore_user_state(void *file)
{
	int version;
	int id;
	area_waypoint_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &id, 4);
	while (id != -2) {
		spawn_search("s=%d?t=%d?u=%d", sid, 2, id);
		entity_t *entity = spawn_search_get();
		if (entity)
			users.append(entity);
		spawn_search_stop();
		vfs_read(file, &id, 4);
	}
}
