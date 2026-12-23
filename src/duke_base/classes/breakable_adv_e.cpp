// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/breakable_adv_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/ai_server.h"
#include "game/game_state.h"
#include "game/game_material.h"
#include "p3/if_rend.h"
#include "pmd/engine_inline.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>
#include "game/map_resources.h"
#include "p3/p3_mesh.h"
#include "p3/p3_render.h"

const char *classname_breakable_adv = "breakable_adv";

static const bool def_outside_lit = true;
static const bool def_boss_damage = false;
static const char *enum_damage_type[] = { "Explosive/Melee", (const char *)0, "Any", (const char *)1, 0 };
static bool def_start_active = true;
static bool def_debris = true;
static int def_damage_type = 0;

evalue_def_t breakable_adv_e::evd_start_active = { breakable_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(breakable_adv_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_debris = { &breakable_adv_e::evd_start_active, "debris", 0, &def_debris, ET_BOOL, 0x0, 1, -1, offsetof(breakable_adv_e, debris), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_damage_type = { &breakable_adv_e::evd_debris, "damage_type", 0, &def_damage_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(breakable_adv_e, damage_type), -1, -1, 0, ME_INT, (void *)enum_damage_type };
evalue_def_t breakable_adv_e::evd_outside_lit = { &breakable_adv_e::evd_damage_type, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(breakable_adv_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_adv_e::evd_boss_damage = { &breakable_adv_e::evd_outside_lit, "boss_damage", 0, &def_boss_damage, ET_BOOL, 0x0, 1, -1, offsetof(breakable_adv_e, boss_damage), -1, -1, 0, ME_BOOL, 0 };

breakable_adv_e::breakable_adv_e()
{
	type |= 0x200000;
	type_user |= 0x2000;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	start_active = def_start_active;
	damage_type = def_damage_type;
	boss_damage = false;
	outside_lit = true;
	debris = def_debris;
	info.valid = false;
	sound = 0;
	sound_started = false;
}

breakable_adv_e::~breakable_adv_e()
{
}

void breakable_adv_e::init()
{
	breakable_e::init();
	init_info();
	active.receive(sid, uid, start_active);
}

void breakable_adv_e::destroy()
{
	map_e::destroy();
	if (sound && info.sound.get_length() > 0 && game_module->sub_e6cf0(0))
		game_module->sub_e6cf0(0)->sounds->remove(info.sound.get_text());
	if (sound)
		snd_delete(sound);
	sound = 0;
	if (boss_damage)
		game_module->sub_e7f10(0, 0, 0);
}

// src/duke_base/classes/breakable_adv_e.cpp; 19 bytes: the stores of life_min and life_max and the load of game_module are two instructions later than ours; tried 14 orders of the statements. Suspected cause: scheduling after another form of the sum of the size.
// The first surface that breaks decides about the material of the pieces.
void breakable_adv_e::init_info()
{
	if (!mesh_item)
		return;
	mesh_table_t *model = (mesh_table_t *)mesh_item->get_mem_fix();
	if (!model)
		return;
	vec3_sub(&info.size, mass.bbox.max, mass.bbox.min);
	info.center.dp()[0] = info.size[0] * 0.5f + mass.bbox.min[0];
	info.center.dp()[1] = info.size[1] * 0.5f + mass.bbox.min[1];
	info.center.dp()[2] = info.size[2] * 0.5f + mass.bbox.min[2];
	info.life_min = 1.0f;
	info.life_max = 1.0f;
	float size2 = info.size[2];
	float total = info.size[0] + info.size[1] + size2;
	info.count = (int)(game_module->sub_e7f40() * total * 0.05f);
	int material = 0;
	unsigned int count = model->count;
	for (unsigned int i = 0; i < count; i++) {
		mesh_t *surface = model->meshes[i];
		if (surface && surface->always && surface->shader) {
			shader_t *shader = (shader_t *)surface->shader->get_mem();
			if (shader && shader->pass_count > 0) {
				material = shader->material_idx;
				break;
			}
		}
	}
	if (mesh_item)
		mesh_item->unfix(1);
	game_material_t *data = (game_material_t *)material_get_data(material);
	if (data) {
		info.material = data;
		info.sound = data->breakable_sound;
		if (info.sound.get_length() > 0) {
			if (sound)
				snd_delete(sound);
			sound = snd_new(info.sound.get_text(), 1, server);
			if (sound)
				snd_delete(sound);
		}
		sound = 0;
	}
	info.valid = true;
}

void breakable_adv_e::damage(object_e *source, float amount)
{
	if (active.value) {
		breakable_e::damage(source, amount);
	}
}

void breakable_adv_e::vf_111()
{
	breakable_e::vf_111();
	tmatcher_t matcher;
	matcher.reset_rules(false);
	matcher.accept_ptr(this);
	decal_remove_from(matcher, server);
	if (debris == true) {
		debris = false;
		spawn_debris();
		if (info.sound.get_length() > 0 && game_module->sub_e6cf0(0) && game_module->sub_e6cf0(0)->sounds->expired(info.sound.get_text(), (float)get_time())) {
			if (sound)
				snd_delete(sound);
			sound = snd_new(info.sound.get_text(), 1, server);
			if (sound) {
				snd_position(sound, get_world_pos());
				snd_distances(sound, 800.0f, 5000.0f);
				snd_play(sound);
				game_module->sub_e6cf0(0)->sounds->add(info.sound.get_text(), (float)get_time());
			}
		}
	}
	if (boss_damage && wm_get_object(0) && wm_get_object(0)->server == server)
		game_module->sub_e7f10(0, 0, 0);
}

// The sound is started once without volume, so that it is loaded when the object breaks.
void breakable_adv_e::c_handler()
{
	entity_t::c_handler();
	if (!sound_started && !sound && info.sound.get_length() > 0 && game_module->sub_e6cf0(0) && game_module->sub_e6cf0(0)->sounds->expired(info.sound.get_text(), (float)server->loc_time)) {
		sound = snd_new(info.sound.get_text(), 1, (entity_proc_t *)-1);
		if (sound) {
			game_module->sub_e6cf0(0)->sounds->add(info.sound.get_text(), (float)server->loc_time);
			snd_volume(sound, 0.0f);
			snd_play(sound);
		}
		sound_started = true;
	}
	if (sound && !snd_playing(sound) && info.sound.get_length() > 0) {
		game_module->sub_e6cf0(0)->sounds->remove(info.sound.get_text());
		snd_delete(sound);
		sound = 0;
	}
	if (boss_damage && wm_get_object(0) && wm_get_object(0)->server == server && field_b0c > 0.0f && health > field_b0c) {
		game_module->sub_e7f10(health, 0, 0);
		game_module->sub_e7f30((int)field_b0c);
	}
}

void breakable_adv_e::spawn_debris()
{
	if (!info.valid)
		return;
	vec3_t origin = get_world_pos();
	float x = origin[0] + info.center[0];
	float y = origin[1] + info.center[1];
	float z = origin[2] + info.center[2];
	if (info.material->breakable_debris.get_length() > 0) {
		actor_debris_e *actor = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		if (actor) {
			if (info.material && strcmp("actor_debris", actor->get_classname()) == 0) {
				actor->sub_655b0(info.material->breakable_debris.get_text());
				actor->amount_min = info.count;
				actor->amount_max = info.count;
				actor->field_c0c = info.life_min;
				actor->field_c10 = info.life_min;
				actor->force_multiplier = info.material->breakable_force * 3.0f;
				actor->field_c28 = info.size;
				actor->sub_65780("color_r", info.material->color_r);
				actor->sub_65780("color_g", info.material->color_g);
				actor->sub_65780("color_b", info.material->color_b);
				actor->field_c74.set(0.0f, 0.0f, 0.0f);
				actor->field_c25 = true;
				actor->field_c1c = true;
				actor->flare_degree = 180.0f;
				actor->mass.r_position.set(x, y, z);
			}
			actor->init();
		}
	}
}
