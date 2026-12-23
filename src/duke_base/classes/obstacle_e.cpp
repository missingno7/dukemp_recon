// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/obstacle_e.h"
#include "p3/p3_collide.h"
#include "game/gen/mover_adv_e.h"
#include "game/gen/utility_track_e.h"
#include "game/gen/obstacle_mgr_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_obstacle = "obstacle";

static const float def_speed = 100.0f;
static const int def_damage = 10;
static const int def_health = 10;

evalue_def_t obstacle_e::evd_manager_name = { model_e::last_evalue_def(), "manager_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(obstacle_e, manager_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t obstacle_e::evd_debris_name = { &obstacle_e::evd_manager_name, "debris_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(obstacle_e, debris_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t obstacle_e::evd_damage = { &obstacle_e::evd_debris_name, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(obstacle_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t obstacle_e::evd_health = { &obstacle_e::evd_damage, "health", 0, &def_health, ET_INT, 0x0, sizeof(int), -1, offsetof(obstacle_e, health), -1, -1, 0, ME_INT, 0 };
evalue_def_t obstacle_e::evd_sound = { &obstacle_e::evd_health, "sound", 0, "", ET_FILE, 0x0, 64, -1, offsetof(obstacle_e, sound), -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t obstacle_e::evd_speed = { &obstacle_e::evd_sound, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(obstacle_e, speed), -1, -1, 0, ME_REAL, 0 };

obstacle_e::obstacle_e()
{
	type |= 2;
	type_user |= 0x20000;
	manager = 0;
	manager_name[0] = 0;
	debris_name[0] = 0;
	sound[0] = 0;
	field_15ac = 0;
	track = 0;
	field_15b0 = -1;
	field_15b4 = -1;
	field_15b8 = 0;
	speed = def_speed;
	damage_ = def_damage;
	health = def_health;
	field_15bc = vec3_t(0.0f, 0.0f, 0.0f);
	s_role = NET_authority;
	c_role = NET_simulated;
}

obstacle_e::~obstacle_e()
{
}

void obstacle_e::init()
{
	model_e::init();
	draw_enabled = false;
	mass.physics = 0;
	field_15b0 = 0;
	field_15b4 = 1;
	field_15b8 = 0;
	if (sound[0]) {
		field_15ac = snd_new(sound, 5, server);
	} else {
		field_15ac = 0;
	}
	mass.stop_matcher.reset_rules(false);
}

void obstacle_e::post_init()
{
	object_e::post_init();
	if (!manager) {
		spawn_search("s=%d?n=%s", sid, manager_name);
		manager = (obstacle_mgr_e *)spawn_search_get();
		spawn_search_stop();
		if (manager) {
			if (manager->get_classname() != classname_obstacle_mgr) {
				error("wrong manager entity type");
				manager = 0;
			}
			manager->obstacles.append(this);
		}
	}
}

void obstacle_e::destroy()
{
	if (field_15ac) {
		snd_delete(field_15ac);
	}
	model_e::destroy();
}

void obstacle_e::c_handler()
{
	model_e::c_handler();
	if (mass.physics && field_15ac) {
		snd_position(field_15ac, mass.r_position);
		if (!snd_playing(field_15ac))
			snd_play(field_15ac);
	}
	if (!track && manager && manager->track) {
		track = manager->track;
		mass.r_position = track->route_point[0];
	}
	if (health <= 0 && draw_enabled && manager)
		vf_129();
}

void obstacle_e::touch(colldesc_t *desc)
{
	object_e::touch(desc);
	if (health > 0) {
		if (draw_enabled && (desc->entity->type & 2)) {
			if (desc->entity->type_user & 0x8000)
				vf_129();
			else if ((desc->entity->type_user & 0x100) || (desc->entity->type_user & 0x20))
				((class_137000 *)desc->entity)->vf_102(2, (float)damage_, field_15bc, this, this);
		} else if (draw_enabled && (desc->entity->type & 0x100) && (desc->entity->type_user & 0x2000)) {
			((object_e *)desc->entity)->damage(this, (float)damage_);
		}
	}
}

void obstacle_e::vf_129()
{
	if (field_15ac && snd_playing(field_15ac))
		snd_stop(field_15ac);
	entity_t *explo = game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explo) {
		explo->set_value("explosion_type", "1");
		explo->set_value("damage_amount", "0");
		explo->init();
		((object_e *)explo)->mass.r_position = mass.r_position;
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris) {
		debris->sub_655b0(debris_name);
		debris->sub_65780("force_multiplier", 3.0f);
		debris->sub_65780("amount_min", 50.0f);
		debris->sub_65780("amount_max", 50.0f);
		debris->sub_65780("scale_min", 0.8f);
		debris->sub_65780("scale_max", 2.0f);
		debris->sub_65780("flare_deg", 180.0f);
		debris->mass.r_position = mass.r_position;
		debris->init();
	}
	if (manager)
		manager->vf_94(this);
	draw_enabled = false;
	mass.physics = 0;
}

void obstacle_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (type == 9) {
		damage += damage;
		if (damage > 30.0f) {
			health = 0;
			return;
		}
	}
	health -= (int)damage;
}

void obstacle_e::store_user_state(void *file)
{
	int version = 1;
	model_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &mass.physics, 1);
	vfs_write(file, &field_15b0, 4);
	vfs_write(file, &field_15b4, 4);
	vfs_write(file, &field_15b8, 4);
	vfs_write(file, &field_15bc, sizeof(vec3_t));
	vfs_write(file, &field_15c8, 1);
}

void obstacle_e::restore_user_state(void *file)
{
	model_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &mass.physics, 1);
	vfs_read(file, &field_15b0, 4);
	vfs_read(file, &field_15b4, 4);
	vfs_read(file, &field_15b8, 4);
	vfs_read(file, &field_15bc, sizeof(vec3_t));
	vfs_read(file, &field_15c8, 1);
	if (!mass.physics && manager) {
		manager->vf_94(this);
		draw_enabled = false;
	}
}
