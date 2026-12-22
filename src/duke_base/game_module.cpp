// The game module object: definition files, materials, helpers that the entities share. File name and all names are ours except where
// the headers say otherwise.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <direct.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <windows.h>
#include "game/gen/game_module_t.h"
#include "game/game_material.h"
#include "game/game_state.h"
#include "game/game_process.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/class_1402d0.h"
#include "game/gen/map_settings_e.h"
#include "game/gen/ui_hdl_black_e.h"
#include "game/gen/ui_hdl_letterbox_e.h"
#include "game/gen/ui_window_e.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"

const char *module_var_name = "game_globals";
void delete_game_process(vprocess_t *process);	// 0xe5dd0

game_module_t::game_module_t()
{
	state = (game_state_t *)mem_sys_alloc(sizeof(game_state_t));
	memset(state, 0, sizeof(game_state_t));
	game = 0;
	process = 0;
	current_settings = 0;
	map_settings.init_mm(32, &mm);
	materials.init_mm(32, &mm);
	force_areas.init_mm(10, &mm);
	messages.init_mm(4, &mm);
	memset(defs, 0, sizeof(defs));
	initialized = false;
	field_84 = false;
	field_85 = false;
	no_decal_materials = 0;
	no_decal_count = 0;
	letterbox_count = 0;
}

game_module_t::~game_module_t()
{
	game_module = 0;
	mem_sys_free(state);
	mem_sys_free(no_decal_materials);
}

int has_game_module()
{
	return game_module != 0;
}

void game_module_t::init()
{
	if (!initialized) {
		material_db_request();
		load_materials();
		initialized = true;
	}
}

void game_module_t::create_game()
{
	if (!game) {
		game = new game_base_proc_t;
		process_add(game, 98, 0, delete_game_process);
	}
}

void game_module_t::release_defs()
{
	if (initialized) {
		lcl_api_release();
		for (int i = 0; i < DEF_COUNT; i++) {
			if (defs[i]) {
				ci_unlock(defs[i]);
				ci_unfix(defs[i]);
				ci_dec_refs(defs[i]);
				defs[i] = 0;
			}
		}
		initialized = false;
	}
}

void game_module_t::shutdown()
{
	if (sys_unregister_var)
		sys_unregister_var(module_var_name);
	free_materials();
	material_db_release();
	sub_e8ef0(false);
}

void game_module_t::load_materials()
{
	def_pool_t *pool = 0;
	game_material_t *default_material = 0;
	game_material_t *material = 0;

	mem_sys_free(no_decal_materials);
	no_decal_materials = 0;
	no_decal_count = 0;
	c_item_t *item = mm_precache("materials/materials.def");
	if (item)
		pool = (def_pool_t *)ci_get_mem_fix(item);
	for (int i = 0; i < 256; i++) {
		if (pool) {
			def_obj_t *def = pool->find(material_idx2name(i), -1);
			if (def) {
				material = new game_material_t;
				material->index = i;
				material->load(def);
				materials.append(material);
				if (!material->decals)
					no_decal_count++;
			}
			material_set_data(i, material);
			if (material && !default_material)
				default_material = material;
		} else {
			material_set_default_data(0);
			material_set_data(i, 0);
		}
	}
	no_decal_materials = (int *)mem_sys_alloc(no_decal_count * sizeof(int));
	int n = 0;
	for (vptrlist_t::node_t *node = materials.get_first(); node; node = materials.get_next(node)) {
		game_material_t *m = (game_material_t *)vptrlist_t::get_ptr(node);
		if (!m->decals)
			no_decal_materials[n++] = m->index;
	}
	material_set_default_data(default_material);
	if (item) {
		if (pool)
			ci_unfix(item);
		ci_dec_refs(item);
	}
}

void game_module_t::free_materials()
{
	for (int i = 0; i < 256; i++)
		material_set_data(i, 0);
	while (materials.get_count()) {
		delete (game_material_t *)vptrlist_t::get_ptr(materials.get_first());
		materials.remove_first();
	}
}

kill_stats_t *game_module_t::sub_e6cf0(entity_proc_t *server)
{
	if (game)
		return game->kill_stats;
	return 0;
}

int game_module_t::sub_e6eb0()
{
	static cvar_t *debug = cvar_get("g_debug");
	static float next_time = 0.0f;
	static int value = 0;
	float time = sys_get_time();

	if (time > next_time && debug) {
		value = atoi(debug->value);
		next_time = time + 0.5f;
	}
	return value;
}

void game_module_t::sub_e6f30(map_settings_e *settings)
{
	int found = 0;
	vptrlist_t::node_t *node = map_settings.get_first();

	while (node && !found) {
		if (((map_settings_e *)node->ptr)->server == settings->server)
			found = 1;
		else
			node = map_settings.get_next(node);
	}
	if (!found) {
		map_settings.append(settings);
		if (map_settings.get_count() == 1)
			current_settings = (map_settings_e *)map_settings.get_first()->ptr;
	}
}

void game_module_t::sub_e6f90(map_settings_e *settings)
{
	int found = 0;
	vptrlist_t::node_t *node = map_settings.get_first();

	while (node && !found) {
		map_settings_e *s = (map_settings_e *)node->ptr;
		if (s->server == settings->server) {
			found = 1;
			if (map_settings.get_count() == 1) {
				map_settings.remove_first();
				current_settings = 0;
			} else {
				if (s == current_settings)
					current_settings = 0;
				map_settings.remove_ptr(s);
			}
		} else
			node = map_settings.get_next(node);
	}
}

map_settings_e *game_module_t::sub_e7020(entity_proc_t *server)
{
	if (current_settings && current_settings->server == server)
		return current_settings;
	for (vptrlist_t::node_t *node = map_settings.get_first(); node; node = map_settings.get_next(node)) {
		map_settings_e *s = (map_settings_e *)node->ptr;
		if (s->server == server) {
			current_settings = s;
			return s;
		}
	}
	return 0;
}

actor_player_e *game_module_t::sub_e7060(entity_proc_t *server)
{
	actor_player_e *player = 0;

	if (wm_get_input) {
		entity_t *e = wm_get_input(0);
		if (e) {
			if ((e->type & 2) && (e->type_user & 0x100) && (e->server == server || !server))
				return (actor_player_e *)e;
			if ((e->type & 2) && (e->type_user & 0x200)) {
				spawn_search("s=%d?t=%d?Y=%d", e->sid, 2, 0x100);
				entity_t *p = spawn_search_get();
				if (p)
					player = (actor_player_e *)p;
				spawn_search_stop();
			}
		}
	}
	return player;
}

actor_camera_e *game_module_t::sub_e70e0(entity_proc_t *server)
{
	actor_camera_e *camera = 0;

	if (wm_get_object) {
		entity_t *e = wm_get_object(0);
		if (e && (e->type & 2) && (e->type_user & 0x200) && e->server == server)
			return (actor_camera_e *)e;
	}
	if (server) {
		spawn_search("s=%d?t=%d?Y=%d", server->sid, 2, 0x200);
		entity_t *e = spawn_search_get();
		if (e)
			camera = (actor_camera_e *)e;
		spawn_search_stop();
	} else if (game && game->world) {
		spawn_search("s=%d?t=%d?Y=%d", game->world->sid, 2, 0x200);
		entity_t *e = spawn_search_get();
		if (e)
			camera = (actor_camera_e *)e;
		spawn_search_stop();
	}
	return camera;
}

void game_module_t::sub_e7170(float fade, bool a2, bool a3)
{
	ui_window_e *window = ui_wget("system_02", "black", 0);
	if (window)
		((ui_hdl_black_e *)window->handler_entity)->sub_9eae0(fade, a2, a3);
}

float game_module_t::sub_e71b0()
{
	float fade = 0.0f;
	ui_window_e *window = ui_wget("system_02", "black", 0);
	if (window)
		fade = ((ui_hdl_black_e *)window->handler_entity)->sub_9ed30();
	return fade;
}

void game_module_t::sub_e71f0(object_e *object, const vec3_t &offset, edit_draw_command_t *commands, int *command_count, vec3_t *points, int *point_count, unsigned int color)
{
	bbox_t box;
	matrix_t m;

	m.unify();
	m.translate(object->mass.r_position);
	m.rotate(object->mass.c_rotation);
	m.translate(offset);
	box.set(-object->mass.dimensions[0], -object->mass.dimensions[1], -object->mass.dimensions[2], object->mass.dimensions[0], object->mass.dimensions[1], object->mass.dimensions[2]);
	box.expand();
	box.transform(&m);

	points[*point_count] = box.transformed[0];
	points[*point_count + 1] = box.transformed[1];
	points[*point_count + 2] = box.transformed[3];
	points[*point_count + 3] = box.transformed[2];
	points[*point_count + 4] = box.transformed[0];
	commands[*command_count].type = DTE_LINE_STRIP;
	commands[*command_count].offset = *point_count;
	commands[*command_count].count = 5;
	commands[*command_count].color = color;
	*point_count += 5;
	(*command_count)++;

	points[*point_count] = box.transformed[4];
	points[*point_count + 1] = box.transformed[5];
	points[*point_count + 2] = box.transformed[7];
	points[*point_count + 3] = box.transformed[6];
	points[*point_count + 4] = box.transformed[4];
	commands[*command_count].type = DTE_LINE_STRIP;
	commands[*command_count].offset = *point_count;
	commands[*command_count].count = 5;
	commands[*command_count].color = color;
	*point_count += 5;
	(*command_count)++;

	points[*point_count] = box.transformed[0];
	points[*point_count + 1] = box.transformed[4];
	commands[*command_count].type = DTE_LINE;
	commands[*command_count].offset = *point_count;
	commands[*command_count].count = 2;
	commands[*command_count].color = color;
	*point_count += 2;
	(*command_count)++;

	points[*point_count] = box.transformed[1];
	points[*point_count + 1] = box.transformed[5];
	commands[*command_count].type = DTE_LINE;
	commands[*command_count].offset = *point_count;
	commands[*command_count].count = 2;
	commands[*command_count].color = color;
	*point_count += 2;
	(*command_count)++;

	points[*point_count] = box.transformed[3];
	points[*point_count + 1] = box.transformed[7];
	commands[*command_count].type = DTE_LINE;
	commands[*command_count].offset = *point_count;
	commands[*command_count].count = 2;
	commands[*command_count].color = color;
	*point_count += 2;
	(*command_count)++;

	points[*point_count] = box.transformed[2];
	points[*point_count + 1] = box.transformed[6];
	commands[*command_count].type = DTE_LINE;
	commands[*command_count].offset = *point_count;
	commands[*command_count].count = 2;
	commands[*command_count].color = color;
	*point_count += 2;
	(*command_count)++;
}

unsigned char game_module_t::sub_e7720(const char *name)
{
	unsigned char check = 0;
	const char *s = name;

	if (*s) {
		int i = 0;
		do {
			char c = *s;
			if (c > '@' && c < '[')
				c += ' ';
			check ^= (c - '@') << (i % 3);
			s++;
			i++;
		} while (*s);
	}
	if (!check)
		check = 1;
	return check;
}

void game_module_t::sub_e7780(object_e *object, vec3_t *normal)
{
	vdatalist_t *history = phys_collide_history(object->server);
	if (!history) {
		error("<game_globals>::get_collision_plane_normal([%s]) : NO COLLIDE HISTORY!", object->name);
		return;
	}
	vdatalist_t::node_t *node = history->get_first();
	if (!node) {
		error("<game_globals>::get_collision_plane_normal([%s]) : HISTORY LIST EMPTY!", object->name);
		return;
	}
	colldesc_t *desc = (colldesc_t *)vdatalist_t::get_data(node);
	if (!desc) {
		error("<game_globals>::get_collision_plane_normal([%s]) : NO COLLISION DESCRIPTION!", object->name);
		return;
	}
	normal->set(desc->plane[0], desc->plane[1], desc->plane[2]);
	normal->normalize();
}

void game_module_t::sub_e7850(int **materials, int *count)
{
	*materials = no_decal_materials;
	*count = no_decal_count;
}

void game_module_t::sub_e7d00()
{
	ui_window_e *window = ui_wget("system_03", "letterbox", 0);
	ui_window_e *view = ui_wget("screen", "game_view", 0);

	if (window) {
		ui_hdl_letterbox_e *letterbox = (ui_hdl_letterbox_e *)window->handler_entity;
		if (letterbox->state == 0 || letterbox->state == 3) {
			ui_wshow(window, 0);
			letterbox->sub_a2fa0();
			if (view)
				ui_whide(view);
		}
	}
}

void game_module_t::sub_e7d70()
{
	ui_window_e *view = ui_wget("screen", "game_view", 0);
	ui_window_e *window = ui_wget("system_03", "letterbox", 0);

	if (window) {
		ui_hdl_letterbox_e *letterbox = (ui_hdl_letterbox_e *)window->handler_entity;
		if (letterbox->state == 1 || letterbox->state == 2) {
			if (view && (game->mode == 7 || game->mode == 10) && !game->paused)
				ui_wshow(view, 0);
			letterbox->sub_a2fc0();
			ui_wshow(window, 0);
		}
	}
}

static cvar_t *gravity_var = 0;
static float gravity_value = 0.0f;
static float gravity_time = -1.1f;

void game_module_t::sub_e7e00(object_e *object, vec3_t *gravity)
{
	double time = object->server->loc_time;

	if (gravity) {
		if (!gravity_var)
			gravity_var = cvar_get("g_gravity");
		if (time - gravity_time > 1.0)
			gravity_value = (float)atof(gravity_var->get_value());
		gravity->set(0.0f, -gravity_value, 0.0f);
		*gravity *= object->mass.weight;
		map_settings_e *settings = game_module->sub_e7020(object->server);
		if (settings)
			*gravity *= settings->gravity_scale * 0.01f;
	}
}

void game_module_t::sub_e7f10(int a1, int a2, int a3)
{
	state->stats.field_14c = a1;
	state->stats.field_150 = a2;
}

void game_module_t::sub_e7f30(int a1)
{
	state->stats.field_154 = a1;
}

float game_module_t::sub_e7f40()
{
	static cvar_t *effects = cvar_get("g_effects");
	static double last_time = 0.0;
	static float value = 1.0f;
	double time = sys_get_time();

	if (effects && (last_time == 0.0 || time - last_time > 1.0)) {
		value = ((float)atof(effects->get_value()) + 1.0f) * 0.3333f;
		if (value >= 0.9f)
			value = 1.0f;
		last_time = time;
	}
	return value;
}

int game_module_t::sub_e8030()
{
	if (sub_e7f40() >= 0.9f)
		return 2;
	if (sub_e7f40() >= 0.5f)
		return 1;
	return 0;
}

void game_module_t::sub_e8240(const char *impulse, char **out)
{
	char key[64];
	int joystick = inp_joy_get_count() > 0 && v_atoi(cvar_get("i_joystick1")->get_value());

	strcpy(key, sub_e8480(impulse, false));
	if (islower(*impulse))
		strlwr(key);
	else
		strupr(key);
	strcpy(*out, key);
	*out += strlen(key);
	**out = '\0';
	if (joystick) {
		strcat(*out, " / ");
		*out += 3;
		strcpy(key, sub_e8480(impulse, true));
		if (islower(*impulse))
			strlwr(key);
		else
			strupr(key);
		strcat(*out, key);
		*out += strlen(key);
		**out = '\0';
	}
}

void game_module_t::sub_e83d0(const char *file, char **out)
{
	void *f = vfs_open(file, 0, 0666);
	if (f) {
		char *text = (char *)mem_sys_alloc(5012);
		int n = vfs_read(f, text, 5011);
		text[n] = '\0';
		for (char *s = text; *s; s++) {
			if (*s == '\n') {
				strcpy(*out, " <BR>");
				*out += 5;
			} else if (*s != '\r') {
				**out = *s;
				*out += 1;
			}
		}
		mem_sys_free(text);
		vfs_close(f);
		**out = '\0';
	} else
		**out = '\0';
}

const char *game_module_t::sub_e8480(const char *impulse, bool joystick)
{
	for (int i = 0; i < 255; i++) {
		impulse_t *p = inp_impulse_get(i);
		if (p->refs && stricmp(p->alias, impulse) == 0) {
			trigger_t *trigger = inp_trigger_impulsealias(p->alias, 0, 0);
			while (trigger) {
				int code = trigger - inp_trigger(0);
				if ((code < 280 && !joystick) || (code >= 280 && joystick))
					return trigger->name;
				trigger = inp_trigger_impulsealias(p->alias, 0, trigger);
			}
		}
	}
	return "??";
}
