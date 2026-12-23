// Properties of the surface materials. In the original this code follows the game module object in one file; all names are ours except the
// keys of the definition file.
#include "game/menu_command.h"
#include <stdlib.h>
#include <string.h>
#include "game/game_material.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_debris_e.h"
#include "p3/p3_system.h"

extern const char *classname_actor_debris;

game_material_t::game_material_t()
{
	breakable_debris.set("generic");
	breakable_force = 1.0f;
	color_r = 1.0f;
	color_g = 1.0f;
	color_b = 1.0f;
	unk_0 = 1.0f;
	footstep_count = 0;
	footstep_names = 0;
	footstep_sounds = 0;
	footland_count = 0;
	footland_names = 0;
	footland_sounds = 0;
	index = 0;
	decals = true;
}

game_material_t::~game_material_t()
{
	clear();
}

void game_material_t::free_sounds()
{
	int i;

	for (i = 0; i < footstep_count; i++) {
		if (footstep_names[i])
			mem_sys_free(footstep_names[i]);
		if (footstep_sounds[i])
			snd_delete(footstep_sounds[i]);
	}
	mem_sys_free(footstep_names);
	mem_sys_free(footstep_sounds);
	footstep_names = 0;
	footstep_sounds = 0;
	footstep_count = 0;
	for (i = 0; i < footland_count; i++) {
		if (footland_names[i])
			mem_sys_free(footland_names[i]);
		if (footland_sounds[i])
			snd_delete(footland_sounds[i]);
	}
	mem_sys_free(footland_names);
	mem_sys_free(footland_sounds);
	footland_names = 0;
	footland_sounds = 0;
	footland_count = 0;
}

void game_material_t::load(def_obj_t *def)
{
	void *pos;
	const char *value;
	int i;

	if (!def)
		return;
	clear();
	for (const char *key = def->get_entry_first(&pos); key; key = def->get_entry_next(&pos))
		set_value(key, def);

	footstep_count = 0;
	while ((value = def->get_value("footstep", footstep_count)) != 0 && *value)
		footstep_count++;
	footstep_names = (char **)mem_sys_alloc(footstep_count * sizeof(char *));
	footstep_sounds = (snd_element_t **)mem_sys_alloc(footstep_count * sizeof(snd_element_t *));
	for (i = 0; i < footstep_count; i++) {
		value = def->get_value("footstep", i);
		footstep_names[i] = (char *)mem_sys_alloc(strlen(value) + 1);
		strcpy(footstep_names[i], value);
		footstep_sounds[i] = 0;
	}

	footland_count = 0;
	while ((value = def->get_value("footland", footland_count)) != 0 && *value)
		footland_count++;
	footland_names = (char **)mem_sys_alloc(footland_count * sizeof(char *));
	footland_sounds = (snd_element_t **)mem_sys_alloc(footland_count * sizeof(snd_element_t *));
	for (i = 0; i < footland_count; i++) {
		value = def->get_value("footland", i);
		footland_names[i] = (char *)mem_sys_alloc(strlen(value) + 1);
		strcpy(footland_names[i], value);
		footland_sounds[i] = 0;
	}
}

void game_material_t::clear()
{
	free_sounds();
}

void game_material_t::play_footstep(const vec3_t &pos)
{
	int i = rand() % footstep_count;

	if (!footstep_sounds[i])
		footstep_sounds[i] = snd_new(footstep_names[i], 1, (entity_proc_t *)-1);
	if (footstep_sounds[i]) {
		snd_position(footstep_sounds[i], pos);
		snd_distances(footstep_sounds[i], 1000.0f, 5000.0f);
		snd_play(footstep_sounds[i]);
	}
}

void game_material_t::play_footland(const vec3_t &pos)
{
	int i = rand() % footland_count;

	if (!footland_sounds[i])
		footland_sounds[i] = snd_new(footland_names[i], 1, (entity_proc_t *)-1);
	if (footland_sounds[i]) {
		snd_position(footland_sounds[i], pos);
		snd_distances(footland_sounds[i], 1000.0f, 5000.0f);
		snd_play(footland_sounds[i]);
	}
}

void game_material_t::set_value(const char *key, def_obj_t *def)
{
	if (!strcmp("breakable_debri", key))
		breakable_debris.set(def->get_value(key, -1));
	else if (!strcmp("breakable_sound", key))
		breakable_sound.set(def->get_value(key, -1));
	else if (!strcmp("breakable_force", key))
		breakable_force = def->get_real(key, -1);
	else if (!strcmp("bullet_script", key))
		bullet_script.set(def->get_value(key, -1));
	else if (!strcmp("bullet_decal", key))
		bullet_decal.set(def->get_value(key, -1));
	else if (!strcmp("dust_script", key))
		dust_script.set(def->get_value(key, -1));
	else if (!strcmp("surface_decal", key))
		surface_decal.set(def->get_value(key, -1));
	else if (!strcmp("decals", key))
		decals = v_atoi(def->get_value(key, -1)) != 0;
	else if (!strcmp("color_r", key))
		color_r = def->get_real(key, -1);
	else if (!strcmp("color_g", key))
		color_g = def->get_real(key, -1);
	else if (!strcmp("color_b", key))
		color_b = def->get_real(key, -1);
}

unsigned long game_material_t::get_color()
{
	return ((((~0 << 8) | (unsigned char)(color_b * 255.0f)) << 8 | (unsigned char)(color_g * 255.0f)) << 8) | (unsigned char)(color_r * 255.0f);
}

void game_material_t::precache(entity_proc_t *server)
{
	int i;
	entity_t *e;

	for (i = 0; i < footstep_count; i++)
		snd_delete(snd_new(footstep_names[i], 1, (entity_proc_t *)-1));
	for (i = 0; i < footland_count; i++)
		snd_delete(snd_new(footland_names[i], 1, (entity_proc_t *)-1));
	if (breakable_sound.get_length() > 0)
		snd_delete(snd_new(breakable_sound.get_text(), 1, (entity_proc_t *)-1));
	if (breakable_debris.get_length() > 0) {
		actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
		debris->sub_655b0(breakable_debris.get_text());
		debris->init();
		srv_kill(server, debris);
	}
	if (bullet_script.get_length() > 0) {
		e = srv_spawn_script(server, bullet_script.get_text(), 0);
		if (e)
			srv_kill(server, e);
	}
	if (bullet_decal.get_length() > 0) {
		e = srv_spawn_script(server, bullet_decal.get_text(), 0);
		if (e)
			srv_kill(server, e);
	}
	if (dust_script.get_length() > 0) {
		e = srv_spawn_script(server, dust_script.get_text(), 0);
		if (e)
			srv_kill(server, e);
	}
	if (surface_decal.get_length() > 0) {
		e = srv_spawn_script(server, surface_decal.get_text(), 0);
		if (e)
			srv_kill(server, e);
	}
}
