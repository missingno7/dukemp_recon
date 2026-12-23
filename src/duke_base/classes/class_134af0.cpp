

// Names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/class_134af0.h"
#include "game/gen/spawner_entity_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_state.h"
#include "game/ai_server.h"
#include "game/api.h"
#include "p3/p3_collide.h"
#include "p3/p3_defs.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

const char **denum_contents(void *data);
static const char *enum_contents_nothing[] = { "Nuke", (const char *)0, 0 };
static const char *enum_contents_ego[] = { "Nuke", (const char *)0, "Small Ego", (const char *)1, "Large Ego", (const char *)2, 0 };
static const char *enum_contents_nuke[] = { "Nuke", (const char *)0, 0 };
static const char *enum_contents_bullet[] = { "Nuke", (const char *)0, "Small Bullet", (const char *)1, "Large Bullet", (const char *)2, "Small Ego", (const char *)3, "Large Ego", (const char *)4, 0 };
static const char *enum_contents_c5[] = { "Nuke", (const char *)0, "Small C5", (const char *)1, "Large C5", (const char *)2, 0 };
static const char *enum_contents_glopp[] = { "Nuke", (const char *)0, "Small Glopp", (const char *)1, "Large Glopp", (const char *)2, 0 };
static const char *enum_scheme_type[] = { "Map Default", (const char *)0, "01:Towering Terror", (const char *)1, "02:Chinatown Chiller", (const char *)2, "03:Metro Madness", (const char *)3, "04:Unholy Underworld", (const char *)4, "05:Fearsome Factory", (const char *)5, "06:Shipping Strain", (const char *)6, "07:Deviant Drilling", (const char *)7, "08:Orbital Oblivion", (const char *)8, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_contents = 0;
static int def_scheme_type = 0;
static bool def_ambient = false;

evalue_def_t class_134af0::evd_contents = { actor_model_e::last_evalue_def(), "contents", 0, &def_contents, ET_DENUM, 0x2, 4, 1, offsetof(class_134af0, contents), -1, offsetof(class_134af0, contents_count), 0, ME_INT, (void *)denum_contents };
evalue_def_t class_134af0::evd_rotation = { &class_134af0::evd_contents, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, offsetof(class_134af0, mass.c_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_134af0::evd_scheme_type = { &class_134af0::evd_rotation, "scheme_type", 0, &def_scheme_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(class_134af0, scheme_type), -1, -1, 0, ME_INT, (void *)enum_scheme_type };
evalue_def_t class_134af0::evd_ambient = { &class_134af0::evd_scheme_type, "ambient", 0, &def_ambient, ET_BOOL, 0x0, 1, -1, offsetof(class_134af0, ambient), -1, -1, 0, ME_BOOL, 0 };

class_134af0::class_134af0()
{
	type_user |= 0x4000000;
	contents_count = 0;
	contents = 0;
	scheme_type = def_scheme_type;
	destroyed.assign(PA_output);
	destroyed.set_type(PT_logical);
	regp(&destroyed, "destroyed");
	field_c10 = 0;
	mass.c_rotation = def_rotation;
	ambient = def_ambient;
	field_c00 = 0;
	field_c08 = 0;
	field_c0c = 0;
	field_c14 = -1;
	field_c18 = 0;
	field_bfc = 15.0f;
	explode.assign(PA_input);
	explode.set_type(PT_logical);
	regp(&explode, "explode");
	s_role = NET_authority;
	c_role = NET_simulated;
}

class_134af0::~class_134af0()
{
}

void class_134af0::init()
{
	field_b1c = false;
	class_137378::init();
	sub_68a50();
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(0x100, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	if (ambient) {
		gravity_disabled = true;
		mass.physics = 0;
	}
}

void class_134af0::post_init()
{
	object_e::post_init();
	tmatcher_t matcher;
	vec3_t up(0.0f, mass.dimensions[1], 0.0f);
	vec3_t down(0.0f, -mass.dimensions[1], 0.0f);
	vec3_t top, bottom;
	top.addm(mass.r_position, up);
	bottom.addm(mass.r_position, down);
	matcher.reset_rules(false);
	matcher.accept_superset(0x100, 0, true);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.deny_superset(0x100, 0x400, false);
	vec3_t hit;
	if (phys_bound_collide(server, top, bottom, vec3_t(mass.dimensions[0], 0.1f, mass.dimensions[2]), &hit, &matcher, &matcher))
		mass.r_position[1] += hit[1] - bottom[1];
	set_transforms_dirty();
}

void class_134af0::destroy()
{
	class_137378::destroy();
	if (field_c00) {
		if (game_module->sub_e6cf0(0))
			game_module->sub_e6cf0(0)->sounds->remove(field_c0c);
		snd_delete(field_c00);
	}
	field_c00 = 0;
	if (field_c18)
		field_c18->refs--;
	field_c18 = 0;
}

void class_134af0::sub_68230()
{
	spawn_search("s=%d?u=%d", sid, field_c14);
	entity_t *entity = spawn_search_get();
	spawn_search_stop();
	if (!entity || entity->get_classname() != classname_spawner_entity) {
		entity = srv_spawn_entity(server, classname_spawner_entity, 0);
		if (entity) {
			strcpy(entity->name, "exploder");
			((object_e *)entity)->mass.r_position = mass.r_position;
			entity->set_value_size("spawnscript", contents_count);
			for (int i = 0; i < contents_count; i++)
				entity->set_value("spawnscript", i, get_content_script(i));
			char type_name[12];
			sprintf(type_name, "%d", 3);
			entity->set_value("spawn_type", type_name);
			entity->init();
		}
	}
	field_c18 = (spawner_entity_e *)entity;
	if (entity) {
		field_c14 = entity->uid;
		entity->refs++;
	}
}

const char **denum_contents(void *data)
{
	class_134af0 *object = (class_134af0 *)data;
	if (object->field_bf4 == 0) {
		if (object->field_bf8 == 0)
			return enum_contents_ego;
		if (object->field_bf8 > 0)
			return enum_contents_nuke;
	} else if (object->field_bf4 == 1) {
		if (object->field_bf8 == 0)
			return enum_contents_bullet;
		if (object->field_bf8 == 1)
			return enum_contents_c5;
		if (object->field_bf8 == 2)
			return enum_contents_glopp;
	}
	return enum_contents_nothing;
}

void class_134af0::sub_683d0(const char *type_name, int variant)
{
	def_pool_t *pool = game_module->sub_e6d10(DEF_EXPLODERS);
	if (pool) {
		field_c08 = pool->find(type_name, -1);
		if (field_c08) {
			int part = game_module->sub_e9270(server->name, 0, 0);
			set_model_skin(field_c08->get_value("model_path", part), field_c08->get_value("skin_path", variant + part * 10));
			field_c0c = field_c08->get_value("break_sound", part);
			field_c00 = snd_new(field_c0c, 0, server);
			field_c04 = field_c08->get_value("debri_type", part);
		}
	}
}

const char *class_134af0::get_content_script(int index)
{
	if (index >= 0 && index <= contents_count - 1) {
		int item = contents[index];
		if (item == 0)
			return "scripts/pwrup/nuke.sc";
		if (field_bf4 == 0) {
			if (field_bf8 == 0) {
				if (item == 1)
					return "scripts/pwrup/shealth.sc";
				if (item == 2)
					return "scripts/pwrup/lhealth.sc";
			}
		} else if (field_bf4 == 1) {
			if (field_bf8 == 0) {
				if (item == 1)
					return "scripts/pwrup/sbullet.sc";
				if (item == 2)
					return "scripts/pwrup/lbullet.sc";
				if (item == 3)
					return "scripts/pwrup/shealth.sc";
				if (item == 4)
					return "scripts/pwrup/lhealth.sc";
			} else if (field_bf8 == 1) {
				if (item == 1)
					return "scripts/pwrup/sc5.sc";
				if (item == 2)
					return "scripts/pwrup/lc5.sc";
			} else if (field_bf8 == 2) {
				if (item == 1)
					return "scripts/pwrup/sglopp.sc";
				if (item == 2)
					return "scripts/pwrup/lglopp.sc";
			}
		}
	}
	return 0;
}

void class_134af0::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (mass.physics && (server->flags & 8)) {
		field_bfc -= damage;
		if (field_bfc <= 0.0f) {
			mass.physics = 0;
			unsigned char message = 1;
			net_send(&message, sizeof(message), true);
		}
	}
}

void class_134af0::vf_144()
{
	mass.physics = 0;
	if (field_c18) {
		field_c18->sub_b5f70();
	}
}

void class_134af0::vf_106(unsigned char message)
{
	switch (message) {
	case 1:
		vf_144();
		return;
	default:
		return;
	}
}

void class_134af0::c_handler()
{
	if (!ambient) {
		class_137378::c_handler();
		if (field_c00 && !snd_playing(field_c00)) {
			if (game_module->sub_e6cf0(0))
				game_module->sub_e6cf0(0)->sounds->remove(field_c0c);
		}
		if (!field_c18)
			sub_68230();
		if (explode.changed) {
			explode.reset();
			vf_102(0, field_bfc + 100.0f, vec3_t(0.0f, 0.0f, 0.0f), 0, 0);
		}
	}
}

void class_134af0::vf_145(int how)
{
	draw_enabled = false;
	mass.physics = 0;
	if (field_c00 && game_module->sub_e6cf0(0) && game_module->sub_e6cf0(0)->sounds->expired(field_c0c, (float)server->loc_time)) {
		snd_play(field_c00);
		game_module->sub_e6cf0(0)->sounds->add(field_c0c, (float)server->loc_time);
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris && !strcmp("actor_debris", debris->get_classname())) {
		debris->sub_655b0(field_c04.get_text());
		debris->sub_65780("force_multiplier", how + 2.0f);
		debris->sub_65780("amount_min", 8.0f);
		debris->sub_65780("amount_max", 12.0f);
		debris->sub_65780("scale_min", 1.0f);
		debris->sub_65780("scale_max", 2.0f);
		debris->sub_65780("flare_deg", 360.0f);
		debris->mass.r_position = get_world_pos();
		debris->init();
	}
	if (how > -1 && field_bf8 != 0) {
		if (field_bf8 == 1) {
			if (how == 0) {
				actor_explo_e *explo = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
				if (explo) {
					explo->set_value("explosion_type", "1");
					explo->set_value("damage_amount", "40");
					explo->vf_133(field_c10);
					explo->init();
					explo->mass.r_position = mass.r_position;
				}
			} else if (how == 1) {
				actor_explo_e *explo = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
				if (explo) {
					explo->set_value("explosion_type", "2");
					explo->set_value("damage_amount", "60");
					explo->vf_133(field_c10);
					explo->init();
					explo->mass.r_position = mass.r_position;
				}
			}
		} else if (field_bf8 == 2) {
			actor_explo_e *explo = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
			if (explo) {
				explo->set_value("explosion_type", "0");
				explo->vf_133(field_c10);
				explo->init();
				explo->mass.r_position = mass.r_position;
				explo->puddle.used = true;
				explo->puddle.size = mass.dimensions;
			}
		} else if (field_bf8 == 3) {
			actor_explo_e *explo = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
			if (explo) {
				explo->set_value("explosion_type", "1");
				explo->set_value("damage_amount", "40");
				explo->vf_133(field_c10);
				explo->init();
				explo->mass.r_position = mass.r_position;
			}
		}
	}
	destroyed.send(sid, uid, 1);
}

void class_134af0::sub_68a50()
{
	if (game_module->sub_e6d10(DEF_EXPLODERS)) {
		def_obj_t *def = game_module->sub_e6d10(DEF_EXPLODERS)->find(get_default_name(), -1);
		if (def)
			vf_98(def->get_point("dimensions", -1));
	}
}

const char *class_134af0::vf_103(float *)
{
	return "scripts/particles/damage_metal.sc";
}

void class_134af0::store_user_state(void *file)
{
	int version = 1;
	class_137378::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_c14, 4);
	vfs_write(file, &field_bfc, 4);
}

void class_134af0::restore_user_state(void *file)
{
	class_137378::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &field_c14, 4);
	vfs_read(file, &field_bfc, 4);
}

evalue_def_t *class_134af0::get_evalue_root()
{
	return &evd_ambient;
}

