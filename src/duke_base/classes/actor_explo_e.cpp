// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/class_12d858.h"
#include "game/gen/flashlight_e.h"
#include "game/gen/particle_dust_gen_e.h"
#include "game/game_material.h"
#include "game/api.h"
#include "p3/p3_collide.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/explo_effect1_e.h"
#include "game/ai_server.h"
#include "game/game_types.h"
#include <stddef.h>
#include <string.h>

const char *classname_actor_explo = "actor_explo";


static bool def_start_active = true;
evalue_def_t actor_explo_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_explo_e, start_active), -1, -1, 0, ME_BOOL, 0 };
static const char *enum_explosion_type[] = { "Glopp 1", (const char *)0, "Sprite Explo1", (const char *)1, "Effect 1", (const char *)2, 0 };
static int def_explosion_type = 0;
evalue_def_t actor_explo_e::evd_explosion_type = { &actor_explo_e::evd_start_active, "explosion_type", 0, &def_explosion_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(actor_explo_e, explosion_type), -1, -1, 0, ME_INT, (void *)enum_explosion_type };
static float def_explosion_delay = 0.0f;
evalue_def_t actor_explo_e::evd_explosion_delay = { &actor_explo_e::evd_explosion_type, "explosion_delay", 0, &def_explosion_delay, ET_REAL, 0x0, 4, -1, offsetof(actor_explo_e, explosion_delay), -1, -1, 0, ME_REAL, 0 };
static float def_damage_amount = 0.0f;
evalue_def_t actor_explo_e::evd_damage_amount = { &actor_explo_e::evd_explosion_delay, "damage_amount", 0, &def_damage_amount, ET_REAL, 0x0, 4, -1, offsetof(actor_explo_e, damage_amount), -1, -1, 0, ME_REAL, 0 };
static float def_damage_radius = 150.0f;
evalue_def_t actor_explo_e::evd_damage_radius = { &actor_explo_e::evd_damage_amount, "damage_radius", 0, &def_damage_radius, ET_REAL, 0x0, 4, -1, offsetof(actor_explo_e, damage_radius), -1, -1, 0, ME_REAL, 0 };

inline void str_copy(char *d, const char *s)
{
	while ((*d++ = *s++) != 0) {
	}
}

actor_explo_e::actor_explo_e()
{
	type_user |= 8;
	strcpy(name, classname_actor_explo);
	storeable_state = false;
	explosion_type = def_explosion_type;
	field_b20.assign(PA_input);
	field_b20.set_type(PT_logical);
	regp(&field_b20, "active");
	field_b88.assign(PA_output);
	field_b88.set_type(PT_logical);
	regp(&field_b88, "output");
	start_active = def_start_active;
	field_b1d = false;
	mass.physics = 0;
	field_b1c = true;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	field_c44 = 0.0f;
	field_c48 = 0.0f;
	explosion_delay = def_explosion_delay;
	damage_amount = def_damage_amount;
	damage_radius = def_damage_radius;
	field_c38 = false;
	field_c50 = 0.0f;
	light = 0;
	field_c08 = 0.0f;
	field_c04 = 0.0f;
	field_c0c = 0;
	field_c1c.set(0.0f, 0.0f, 0.0f);
	field_c40 = 0;
	puddle.used = false;
	field_c30 = 1.0f;
	field_c34 = 1;
}

actor_explo_e::~actor_explo_e()
{
}

void actor_explo_e::destroy()
{
	actor_model_e::destroy();
	if (light) {
		light->explosion = 0;
		light->activate.send(sid, uid, 0);
		srv_kill(light->server, light);
	}
	light = 0;
}

void actor_explo_e::init()
{
	actor_model_e::init();
	field_b20.send(sid, uid, start_active);
}

void precache_explosions(entity_proc_t *server)
{
	entity_t *entity = game_module->sub_e90e0(server, "scripts/explosions/decal_scorch.sc", 0);
	if (entity)
		srv_kill(server, entity);
	entity = game_module->sub_e9120(server, classname_explo_effect1, 0);
	if (entity) {
		entity->init();
		srv_kill(server, entity);
	}
	entity = game_module->sub_e9120(server, classname_actor_proj_explo, 0);
	if (entity) {
		entity->init();
		srv_kill(server, entity);
	}
	entity = game_module->sub_e9120(server, classname_actor_proj_glopp, 0);
	if (entity) {
		entity->init();
		srv_kill(server, entity);
	}
	entity = game_module->sub_e9120(server, classname_flashlight, 0);
	if (entity) {
		entity->init();
		srv_kill(server, entity);
	}
	entity = game_module->sub_e9120(server, classname_sprite_explosion, 0);
	if (entity) {
		entity->init();
		srv_kill(server, entity);
	}
}

void actor_explo_e::c_handler()
{
	if (field_b1c) {
		actor_mover_e::c_handler();
		field_c44 = (float)server->loc_time;
		field_c48 = (float)server->loc_tdelta;
		if (field_b20.changed) {
			if (field_b20.value == 1) {
				start_active = true;
			} else {
				start_active = false;
			}
			field_b20.reset();
		}
		if (field_c38 == true) {
			if (field_c44 >= field_c50 && !replicated) {
				srv_kill(server, this);
			}
		} else if (start_active == true) {
			explosion_delay -= field_c48;
			if (explosion_delay <= 0.0f) {
				field_b88.send(sid, uid, 1);
				sub_66d20();
				start_active = false;
			}
		}
		sub_66b20();
	}
}

void actor_explo_e::sub_66b20()
{
	if (light) {
		light_pos = get_world_pos();
		light->mass.r_position = light_pos;
		light->set_transforms_dirty();
		switch (field_c0c) {
		case 2:
			if (field_c04 <= 0.0f) {
				field_c0c = 0;
				light->activate.send(sid, uid, 0);
			} else {
				float level = field_c04 / field_c08 * 255.0f;
				light->mass.color.set(level, level, level);
			}
			break;
		case 1:
			if (field_c04 <= 0.0f) {
				field_c0c = 2;
				field_c04 = field_c08 = 0.3f;
				light->activate.send(sid, uid, 1);
				light->mass.color.set(255.0f, 255.0f, 255.0f);
			}
			break;
		}
		field_c04 -= field_c48;
	}
}

void actor_explo_e::vf_131(float delay)
{
	explosion_delay = delay;
}

void actor_explo_e::vf_132(const char *type_name)
{
	int v1 = _stricmp("Glopp 1", type_name);
	if (!v1) {
		explosion_type = v1;
	} else {
		if (!_stricmp("Sprite Explo1", type_name)) {
			explosion_type = 1;
		} else {
			if (!_stricmp("Effect 1", type_name)) {
				explosion_type = 2;
			}
		}
	}
}

void actor_explo_e::vf_133(int kind)
{
	field_c40 = kind;
}

void actor_explo_e::sub_66d20()
{
	switch (explosion_type) {
	case 0:
		sub_67090();
		break;
	case 1:
		sub_671b0();
		break;
	case 2:
		sub_675e0();
		break;
	}
	sub_66d90();
	sub_66e50();
	draw_enabled = false;
	if (!field_b1d) {
		field_c38 = true;
		field_c50 = (field_c44 + 3.0f);
	}
}

void actor_explo_e::sub_66d90()
{
	if (damage_amount <= 0.0f)
		return;
	if (damage_radius <= 0.0f)
		return;
	entity_t *entity = game_module->sub_e9120(server, classname_actor_proj_explo, 0);
	if (entity) {
		entity->init();
		if ((entity->type & 2) && (entity->type_user & 0x400)) {
			class_12d858 *blast = (class_12d858 *)entity;
			blast->mass.r_position = mass.r_position;
			blast->vf_131("radius", damage_radius);
			blast->vf_131("amount", damage_amount);
		}
	}
}

void actor_explo_e::sub_66e50()
{
	tmatcher_t matcher;
	matcher.reset_rules(false);
	matcher.accept_superset(0x100, 0x400, true);
	vec3_t offset(0.0f, 0.0f, 20.0f);
	vec3_t top, bottom;
	top = get_world_pos() + vec3_t(0.0f, 50.0f, 0.0f);
	bottom = get_world_pos() - vec3_t(0.0f, 50.0f, 0.0f);
	colldesc_t *hit = phys_ray_test(server, top, bottom, &matcher, &matcher);
	if (hit) {
		material_t *data = material_get_data(hit->material_idx);
		if (data) {
			game_material_t *material = (game_material_t *)data;
			if (material) {
				for (int i = 0; i < 5; i++) {
					object_e *dust = (object_e *)game_module->sub_e90e0(server, material->dust_script.get_text(), 0);
					if (dust) {
						if (dust->get_classname() == classname_particle_dust_gen) {
							particle_dust_gen_e *gen = (particle_dust_gen_e *)dust;
							gen->life_time *= 3.0f;
							gen->gravity_scale *= 0.5f;
							gen->growth *= 0.25f;
						}
						dust->mass.r_position = hit->local_pos;
						vec3_t &rotation = dust->mass.c_rotation;
						rotation = offset;
						rotation.rotate_yaw(i * 72.0f);
						dust->mass.r_position += dust->mass.c_rotation;
						dust->mass.c_rotation[1] += 10.0f;
						cartes_2_ypr(&dust->mass.c_rotation, dust->mass.c_rotation);
					}
				}
			}
		}
	}
}

void actor_explo_e::sub_67090()
{
	actor_proj_glopp_e *glopp = (actor_proj_glopp_e *)srv_spawn_entity(server, classname_actor_proj_glopp, 0);
	if (glopp) {
		glopp->mass.r_position = get_world_pos();
		glopp->sub_39000(this, 0.2f, true, false);
		glopp->sub_39000((entity_t *)owner, 0.2f, true, false);
		glopp->amount = 1;
		glopp->min_speed = 150.0f;
		glopp->max_speed = 200.0f;
		glopp->spread = 10.0f;
		glopp->puddle.used = puddle.used;
		glopp->puddle.size = puddle.size;
		str_copy(glopp->name, "perm_glopp_puddle");
		glopp->model_scale.set(3.0f, 4.0f, 3.0f);
		glopp->set_value("type", "1");
		glopp->init();
	}
}

void actor_explo_e::sub_671b0()
{
	game_material_t *material = 0;
	entity_t *effect = game_module->sub_e9120(server, classname_sprite_explosion, 0);
	if (effect) {
		effect->init();
		((object_e *)effect)->mass.r_position = get_world_pos();
		((object_e *)effect)->set_transforms_dirty();
	}
	game_module->sub_e6cf0(server)->add_explosions(field_c34, field_c40);
	if (!light) {
		flashlight_e *flash = (flashlight_e *)game_module->sub_e9120(server, classname_flashlight, 0);
		if (flash) {
			flash->mass.distance = 150.0f;
			flash->mass.cast_shadow = 0;
			flash->mass.luminance = 255.0f;
			flash->mass.enlight_object = 1;
			flash->mass.color.set(255.0f, 255.0f, 255.0f);
			flash->mass.r_position = get_world_pos();
			flash->set_transforms_dirty();
			flash->init();
			light = flash;
			flash->start_on = false;
			light_pos = get_world_pos();
			light->activate.send(sid, uid, 0);
			light->explosion = this;
			light->activate.send(sid, uid, 1);
		}
	}
	field_c0c = 1;
	field_c08 = 0.0f;
	field_c04 = 0.0f;
	light_pos = field_c1c;
	decal_params_t params;
	game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
	tmatcher_t matcher;
	matcher.reset_rules(false);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.accept_superset(0x100, 0, true);
	matcher.deny_ptr(this);
	decal_place(server, get_world_pos(), game_module->sub_e7870(server, get_world_pos(), vec3_t(0.0f, 0.0f, 0.0f), 50.0f, &material, &matcher), &matcher, "scripts/explosions/decal_scorch.sc", &params, 0, -1.0f);
	if (material && material->breakable_debris.get_length() > 0) {
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			debris->sub_655b0(material->breakable_debris.get_text());
			debris->sub_65780("force_multiplier", 3.0f);
			debris->sub_65780("amount_min", 5.0f);
			debris->sub_65780("amount_max", 8.0f);
			debris->sub_65780("scale_min", 0.4f);
			debris->sub_65780("scale_max", 0.6f);
			debris->sub_65780("flare_deg", 360.0f);
			debris->mass.r_position = get_world_pos();
			debris->init();
		}
	}
}

void actor_explo_e::sub_675e0()
{
	game_material_t *material = 0;
	explo_effect1_e *effect = (explo_effect1_e *)game_module->sub_e9120(server, classname_explo_effect1, 0);
	if (effect) {
		effect->mass.r_position = get_world_pos();
		effect->mass.position_velocity = mass.position_velocity;
		effect->scale = field_c30;
		effect->init();
	}
	game_module->sub_e6cf0(server)->add_explosions(field_c34, field_c40);
	if (!light) {
		flashlight_e *flash = (flashlight_e *)game_module->sub_e9120(server, classname_flashlight, 0);
		if (flash) {
			flash->mass.distance = 150.0f;
			flash->mass.cast_shadow = 0;
			flash->mass.luminance = 255.0f;
			flash->mass.enlight_object = 1;
			flash->mass.color.set(255.0f, 255.0f, 255.0f);
			flash->mass.r_position = get_world_pos();
			flash->set_transforms_dirty();
			flash->init();
			light = flash;
			flash->start_on = false;
			light_pos = get_world_pos();
			light->activate.send(sid, uid, 0);
			light->explosion = this;
			light->activate.send(sid, uid, 1);
		}
	}
	field_c0c = 1;
	field_c08 = 0.0f;
	field_c04 = 0.0f;
	light_pos = field_c1c;
	tmatcher_t matcher;
	decal_params_t params;
	game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
	matcher.reset_rules(false);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.accept_superset(0x100, 0, true);
	matcher.deny_ptr(this);
	decal_place(server, get_world_pos(), game_module->sub_e7870(server, get_world_pos(), vec3_t(0.0f, 0.0f, 0.0f), 50.0f, &material, &matcher), &matcher, "scripts/explosions/decal_scorch.sc", &params, 0, -1.0f);
	if (material && material->index > 0) {
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			debris->sub_655b0(material_idx2name(material->index));
			debris->sub_65780("force_multiplier", 3.0f);
			debris->sub_65780("amount_min", 5.0f);
			debris->sub_65780("amount_max", 8.0f);
			debris->sub_65780("scale_min", 0.4f);
			debris->sub_65780("scale_max", 0.6f);
			debris->sub_65780("flare_deg", 360.0f);
			debris->mass.r_position = get_world_pos();
			debris->init();
		}
	}
}
