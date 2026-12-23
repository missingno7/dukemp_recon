// The game module object: definition files, materials, helpers that the entities share. File name and all names are ours except where
// the headers say otherwise.
#include "game/menu_command.h"
#include "game/state_dirs.h"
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
#include "p3/if_material.h"

enum {
	INPUT_JOYSTICK = 0x142	// number of the first joystick - 1 among the input devices; name ours
};

extern const int version_major, version_minor, version_build, state_version, scramble_key[12];
extern const float units_per_meter, model_unit;

const int version_major = 1;
const int version_minor = 0;
const int version_build = 1;
const int state_version = 36;
const int scramble_key[12] = { 0x29, 0x6b, 0xd6, 0xeb, 0x2c, 0xa9, 0x3f, 0x21, 0xbb, 0xef, 0x5f, 0x4c };	// read at 0xe7c94 in 0xe7c10 only; name ours
const float units_per_meter = 52.0f;
const float model_unit = 0.1f;	// name ours
float meters_per_unit = 1.0f / units_per_meter;	// 0x1869d8, not used; name ours
float model_unit_inverse = 1.0f / model_unit;	// 0x1869c4, not used; name ours
float model_scale = model_unit * units_per_meter;
float model_scale_inverse = 1.0f / model_scale;	// 0x1869c0, not used; name ours

game_module_t *game_module;	// stands among the variables of this file
const char *module_var_name = "game_globals";
void delete_game_process(vprocess_t *process);	// 0xe5dd0
int sub_e96e0(const char *path, struct _stat *st);
int sub_e96f0(const char *from, const char *to);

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

ai_server_t *game_module_t::sub_e6cf0(entity_proc_t *server)
{
	if (game)
		return game->ai_server;
	return 0;
}

def_pool_t *game_module_t::sub_e6d10(int file)
{
	c_item_t *item;

	if (file >= 0 && file < DEF_COUNT && defs[file]) {
		item = defs[file];
	} else {
		switch (file) {
		case DEF_PLAYER:
			defs[DEF_PLAYER] = mm_precache("scripts/player.def");
			break;
		case DEF_MONSTERS:
			defs[DEF_MONSTERS] = mm_precache("scripts/monst/monsters.def");
			break;
		case DEF_BOSSES:
			defs[DEF_BOSSES] = mm_precache("scripts/monst/bosses.def");
			break;
		case DEF_EXPLODERS:
			defs[DEF_EXPLODERS] = mm_precache("scripts/explosions/exploders.def");
			break;
		case DEF_WEAPONS:
			defs[DEF_WEAPONS] = mm_precache("scripts/weap/weapons.def");
			break;
		case DEF_EPISODES:
			defs[DEF_EPISODES] = mm_precache("scripts/episodes.def");
			break;
		case DEF_EFFECTS:
			defs[DEF_EFFECTS] = mm_precache("scripts/explosions/effects.def");
			break;
		case DEF_LOCAL:
			defs[DEF_LOCAL] = mm_precache("scripts/local.def");
			break;
		case DEF_GFX_DEFAULTS:
			defs[DEF_GFX_DEFAULTS] = mm_precache("scripts/gfx_defaults.def");
			break;
		}
		ci_lock(defs[file]);
		ci_get_mem_fix(defs[file]);
		item = defs[file];
	}
	if (item)
		return (def_pool_t *)ci_get_mem_nofail(defs[file]);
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

void game_module_t::sub_e7170(float fade, bool show2, bool show3)
{
	ui_window_e *window = ui_wget("system_02", "black", 0);
	if (window)
		((ui_hdl_black_e *)window->handler_entity)->sub_9eae0(fade, show2, show3);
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

vec3_t game_module_t::sub_e7870(entity_proc_t *server, const vec3_t &pos, const vec3_t &rot, float distance, game_material_t **material, tmatcher_t *match)
{
	vec3_t point;
	vec3_t dir;
	object_e *object = 0;
	tmatcher_t solid;
	vec3_t sum;
	sum.set(0.0f, 0.0f, 0.0f);
	int count = 0;
	vec3_t start;

	if (material)
		*material = 0;
	start = pos;
	if (!match) {
		solid.reset_rules(false);
		solid.accept_superset(0x100, 0, true);
		solid.deny_superset(0x100, 0x10000, false);
		solid.deny_superset(0x100, 0x20000, false);
		match = &solid;
	}
	for (int i = 0; i < 6; i++) {
		switch (i) {
		case 0: dir.set(0.0f, -1.0f, 0.0f); break;
		case 1: dir.set(-1.0f, 0.0f, 0.0f); break;
		case 2: dir.set(1.0f, 0.0f, 0.0f); break;
		case 3: dir.set(0.0f, 0.0f, -1.0f); break;
		case 4: dir.set(0.0f, 0.0f, 1.0f); break;
		case 5: dir.set(0.0f, 1.0f, 0.0f); break;
		}
		dir.rotate(rot);
		vec3_t end;
		end = start + dir * distance;
		if (phys_ray_collide(server, start, end, &point, match, match)) {
			vdatalist_t::node_t *node = phys_collide_history(server)->get_first();
			if (node) {
				colldesc_t *hit = (colldesc_t *)vdatalist_t::get_data(node);
				if (hit)
					object = (object_e *)hit->entity;
				if (object) {
					vec3_t normal;
					game_module->sub_e7780(object, &normal);
					sum.add(normal);
					count++;
					if (material && !*material)
						*material = (game_material_t *)material_get_data(hit->material_idx);
				}
			}
		}
	}
	if (count > 0) {
		sum = sum / -(float)count;
		sum = pos + sum * 50.0f;
	}
	return sum;
}

// The episode has a key file with the two texts at their places (names ours; what else the file holds is not known).
bool game_module_t::sub_e7c10(int episode)
{
	char path[64];
	char data[5096];
	unsigned int size = 0;

	sprintf(path, "keys/e%03d.key", episode);
	void *file = vfs_open(path, 0, 0666);
	if (file) {
		size = vfs_read(file, data, sizeof(data));
		vfs_close(file);
	}
	for (char *p = data + size - 1; size && p >= data; p--) {
		*p ^= scramble_key[(p - data + episode) % 12];
	}
	if (size >= 308) {
		data[50] = 0;
		if (!strcmp(data + 41, "Purchased")) {
			data[307] = 0;
			if (!strcmp(data + 303, "Game")) {
				return true;
			}
		}
	}
	return false;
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

void game_module_t::sub_e7f10(int amount, const char *icon, int a3)
{
	state->stats.field_14c = amount;
	state->stats.field_150 = icon;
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

// Text of a message in the language of the player: %impulse is replaced by its keys, ~file by the text of a file.
int game_module_t::sub_e8070(const char *text, char *out, int size)
{
	const char *s = text;
	char *p = out;
	char impulse[256];
	char file[256];
	int impulse_length = 0;
	int file_length = 0;
	def_pool_t *pool = sub_e6d10(DEF_LOCAL);

	if (pool) {
		def_obj_t *def = pool->find("translate", -1);
		if (def)
			s = def->get_value(text, -1);
	}
	if (!s || !*s)
		s = text;

	if (p) {
		*out = '\0';
		p = out;

		int i = 0;

		while (s[i] && p - out < size) {
			if (impulse_length == 0 && file_length == 0) {
				if (s[i] == '%') {
					i++;
					impulse[impulse_length++] = s[i++];
				} else if (s[i] == '~') {
					i++;
					file[file_length++] = s[i++];
				} else {
					*p++ = s[i++];
				}
			} else if (impulse_length > 0) {
				if (isalpha(s[i]) && impulse_length < 19) {
					impulse[impulse_length++] = s[i];
					i++;
					impulse[impulse_length] = '\0';
				} else {
					sub_e8240(impulse, &p);
					impulse_length = 0;
				}
			} else if (file_length > 0) {
				if (!isspace(s[i]) && file_length < 64) {
					file[file_length++] = s[i];
					i++;
					file[file_length] = '\0';
				} else {
					sub_e83d0(file, &p);
					file_length = 0;
				}
			}
		}
		*p = '\0';
		if (impulse_length) {
			sub_e8240(impulse, &p);
			*p = '\0';
		}
		if (file_length) {
			sub_e83d0(file, &p);
			*p = '\0';
		}
	}
	return p - out;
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

// How far a ray runs before it leaves the view: it is cut at the left and at the right side plane of the camera.
float game_module_t::sub_e8540(const vec3_t &pos, const vec3_t &dir, float distance)
{
	object_e *camera = (object_e *)wm_get_object(0);
	vec3_t eye(0.0f, 0.0f, 0.0f);
	matrix_t view;
	matrix_t inverse;
	float znear, zfar, fov;

	view.unify();
	inverse.unify();
	rend_projection_get(&znear, &zfar, &fov);
	if (camera) {
		camera->build_camera_matrices(&view, &inverse);
		view.mult_point(&eye, vec3_t(0.0f, 0.0f, 0.0f));
	}
	fov *= 0.52f;
	vec3_t rot;
	vec3_t corner[4];

	corner[0].set(0.0f, 0.0f, 1.0f);
	rot.set(fov, fov, 0.0f);
	corner[0].rotate(rot);
	view.mult_vector(&corner[0]);
	corner[1].set(0.0f, 0.0f, 1.0f);
	rot.set(fov, -fov, 0.0f);
	corner[1].rotate(rot);
	view.mult_vector(&corner[1]);
	corner[2].set(0.0f, 0.0f, 1.0f);
	rot.set(-fov, -fov, 0.0f);
	corner[2].rotate(rot);
	view.mult_vector(&corner[2]);
	corner[3].set(0.0f, 0.0f, 1.0f);
	rot.set(-fov, fov, 0.0f);
	corner[3].rotate(rot);
	view.mult_vector(&corner[3]);
	corner[0] *= 1500.0f;
	corner[1] *= 1500.0f;
	corner[2] *= 1500.0f;
	corner[3] *= 1500.0f;

	vec4_t left, right;
	compute_equation(eye, corner[0], corner[3], &left, 100000.0f);
	compute_equation(eye, corner[1], corner[2], &right, 100000.0f);

	vec3_t end = pos + dir * distance;
	vec3_t hit;
	if (compute_limited_plane_intersection(pos, end, left, &hit, 0.0f) == true) {
		end = hit - pos;
		return end.length();
	}
	if (compute_limited_plane_intersection(pos, end, right, &hit, 0.0f) == true) {
		end = hit - pos;
		return end.length();
	}
	return distance;
}

void game_module_t::sub_e89a0(float x, float y, float duration)
{
	static cvar_t *joystick = cvar_get("i_joystick1");
	static int value = 0;
	static double last_time = 0.0;
	double now = sys_get_time();

	if (joystick && (last_time == 0 || now - last_time > 1.0)) {
		value = v_atoi(joystick->get_value());
		last_time = now;
	}
	if (game && !game->paused && value > 0)
		inp_add_constant_force(value + INPUT_JOYSTICK, (int)x, (int)y, duration);
}

void game_module_t::sub_e8ab0(vec3_t *result, const vec3_t &pos, const vec3_t &target, const vec3_t &old_target, float spring, float damp, float min_distance, float dt)
{
	vec3_t delta;
	delta = pos - target;
	*result = pos;
	float length = delta.length();
	if (length >= min_distance) {
		vec3_t velocity;
		velocity = (old_target - target) * dt;
		float force = (velocity ^ delta) / length * damp + (min_distance - length) * spring;
		delta.normalize();
		delta *= force * dt;
		*result = pos + delta;
	}
}

entity_t *game_module_t::sub_e8be0(entity_t *entity, vec3_t pos, vec3_t dir)
{
	class_137000 *object = 0;
	object_e *blood = 0;
	float scale = -0.5f;

	if (entity->type & 2)
		object = (class_137000 *)entity;
	const char *script = object->vf_103(&scale);
	if (script && atoi(cvar_get("g_gore")->get_value())) {
		blood = (object_e *)game_module->sub_e90e0(object->server, script, 0);
		blood->mass.r_position = pos;
		blood->mass.c_rotation = dir;
		blood->mass.c_rotation.normalize();
		if (!(object->type_user & 2) || !((actor_model_e *)object)->exact_collision_enabled) {
			vec3_t offset;
			offset = blood->mass.c_rotation * object->mass.dimensions[2] * scale;
			blood->mass.r_position += offset;
		}
		cartes_2_ypr(&blood->mass.c_rotation, blood->mass.c_rotation);
		blood->mass.position_velocity = object->vf_100();
		blood->set_transforms_dirty();
	}
	return blood;
}

void game_module_t::sub_e8da0(const char *text, float time)
{
	vptrlist_t::node_t *node = messages.get_first();
	hud_message_t *message = (hud_message_t *)mem_sys_alloc(sizeof(hud_message_t));

	for (; node; node = messages.get_next(node)) {
		hud_message_t *old = (hud_message_t *)vptrlist_t::get_ptr(node);
		if (!strcmp(old->text, text)) {
			old->time = V_MAX(old->time, time);
			mem_sys_free(message);
			return;
		}
	}
	if (message) {
		v_strncpy(message->text, text, sizeof(message->text));
		message->time = time;
		message->unk_54 = 0;
		messages.append(message);
	}
}

void game_module_t::sub_e8e80(float dt)
{
	vptrlist_t::node_t *node = messages.get_first();

	while (node) {
		vptrlist_t::node_t *expired = 0;
		hud_message_t *message = (hud_message_t *)vptrlist_t::get_ptr(node);
		if (message->time >= 0.0f) {
			message->time -= dt;
			if (message->time <= 0.0f) {
				expired = node;
				mem_sys_free(message);
			}
		}
		node = messages.get_next(node);
		if (expired)
			messages.remove_pos(expired);
	}
}

void game_module_t::sub_e8ef0(bool only_expired)
{
	vptrlist_t::node_t *next = messages.get_first();

	while (next) {
		vptrlist_t::node_t *node = next;
		next = messages.get_next(next);
		if (!only_expired || ((hud_message_t *)vptrlist_t::get_ptr(node))->time < 0.0f) {
			mem_sys_free(vptrlist_t::get_ptr(node));
			messages.remove_pos(node);
		}
	}
}

void game_module_t::sub_e8f50(class_1402d0 *area)
{
	if (!force_areas.find_ptr_try(area, 0))
		force_areas.insert(force_areas.get_first(), area);
}

void game_module_t::sub_e8f90(class_1402d0 *area)
{
	vptrlist_t::node_t *node = force_areas.find_ptr_try(area, 0);
	if (node)
		force_areas.remove_pos(node);
}

void game_module_t::sub_e8fc0(entity_proc_t *server, vec3_t *offset, vec3_t *rotation, vec3_t *roll)
{
	vec3_t total_offset(0.0f, 0.0f, 0.0f);
	vec3_t total_rotation(0.0f, 0.0f, 0.0f);

	for (vptrlist_t::node_t *node = force_areas.get_first(); node; node = force_areas.get_next(node)) {
		class_1402d0 *area = (class_1402d0 *)vptrlist_t::get_ptr(node);
		if (area && (!server || area->server == server)) {
			total_offset[0] += area->shake_offset[0];
			total_offset[1] += area->shake_offset[1];
			total_offset[2] += area->shake_offset[2];
			total_rotation[0] += area->shake_rotation[0];
			total_rotation[1] += area->shake_rotation[1];
			total_rotation[2] += area->shake_rotation[2];
		}
	}
	if (offset)
		*offset = total_offset;
	if (rotation) {
		(*rotation)[0] = total_rotation[0];
		(*rotation)[1] = total_rotation[1];
		(*rotation)[2] = 0.0f;
	}
	if (roll) {
		(*roll)[0] = 0.0f;
		(*roll)[1] = 0.0f;
		(*roll)[2] = total_rotation[2];
	}
}

entity_t *game_module_t::sub_e90e0(entity_proc_t *server, const char *script, const char *name)
{
	entity_t *e = srv_spawn_script(server, script, name && *name ? name : script);
	if (e)
		e->storeable_state = 0;
	return e;
}

entity_t *game_module_t::sub_e9120(vprocess_t *server, const char *class_name, const char *name)
{
	static int number = 0;
	entity_t *e = srv_spawn_entity((entity_proc_t *)server, class_name, name);

	if (e)
		e->storeable_state = 0;
	if (!name || !*name)
		sprintf(e->name, "%s%i", class_name, number++);
	return e;
}

int game_module_t::sub_e9180(int button)
{
	int joystick = v_atoi(cvar_get("i_joystick1")->value);
	if (joystick > 0) {
		trigger_t *trigger = inp_trigger(joystick + INPUT_JOYSTICK);
		if (trigger)
			return trigger->buttons[button];
	}
	return 0;
}

int game_module_t::sub_e91d0(int axis)
{
	int joystick = v_atoi(cvar_get("i_joystick1")->value);
	if (joystick > 0) {
		trigger_t *trigger = inp_trigger(joystick + INPUT_JOYSTICK);
		if (trigger) {
			if (trigger->axis[axis] > 0.5f)
				return 1;
			if (trigger->axis[axis] < -0.5f)
				return -1;
		}
	}
	return 0;
}

int game_module_t::sub_e9240(entity_proc_t *server, int *part, int *section)
{
	const char *map = "";

	if (!server)
		server = game->world;
	if (server)
		map = server->name;
	return sub_e9270(map, part, section);
}

int game_module_t::sub_e9270(const char *map, int *part, int *section)
{
	char name[12];
	int e = 0;
	int p = 0;
	int s = 0;

	v_strncpy(name, map, 11);
	if (strlen(name) >= 10) {
		name[10] = '\0';
		s = v_atoi(name + 8) - 1;
	}
	if (strlen(name) >= 6) {
		name[6] = '\0';
		p = v_atoi(name + 4) - 1;
	}
	if (strlen(name) >= 3) {
		name[3] = '\0';
		e = v_atoi(name + 1) - 1;
		if (e < 0)
			e = 0;
	}
	if (p < 0)
		p = 0;
	if (s < 0)
		s = 0;
	if (part)
		*part = p;
	if (section)
		*section = s;
	return e;
}

int sub_e9660(const char *path);
unsigned long sub_e96c0(unsigned long size, char *drives);
int sub_e96e0(const char *path, struct _stat *st);
int sub_e9700(const char *root, char *name, unsigned long size);

// Looks for the drive that holds the file, first the given one. The label of the disc must be "volume" if that is given.
bool game_module_t::sub_e9340(const char *file, const char *volume, const char *drive)
{
	char path[256];
	struct _stat st;
	bool found = false;

	if (drive && *drive && sub_e9660(drive)) {
		sprintf(path, "%s%s", drive, file);
		if (!sub_e96e0(path, &st) && st.st_size)
			found = true;
	}
	if (!found) {
		unsigned long size = sub_e96c0(0, 0);
		char *drives = (char *)mem_sys_alloc(size);
		sub_e96c0(size, drives);
		char *p = drives;
		while (!found && p && strlen(p)) {
			if (sub_e9660(p)) {
				sprintf(path, "%s%s", p, file);
				if (!sub_e96e0(path, &st) && st.st_size) {
					cvar_get("g_cd_drive")->set(p);
					found = true;
				}
			}
			p += strlen(p) + 1;
		}
		mem_sys_free(drives);
	}
	if (found) {
		if (strlen(path) >= 3) {
			char label[256] = { 0 };
			if (strstr(path, ":"))
				strstr(path, ":")[1] = 0;
			sub_e9700(path, label, 255);
			if (volume && strcmp(label, volume))
				found = false;
		}
	}
	return found;
}

bool game_module_t::sub_e9560(char *name, int name_size, char *path, int path_size)
{
	for (int i = 0; i < 100000; i++) {
		char dir[256];
		struct _stat st;
		_getcwd(dir, sizeof(dir));
		v_snprintf0(name, name_size, "dnmp_%05d.bmp", i);
		v_snprintf0(path, path_size, "%s/%s", dir, name);
		if (sub_e96e0(path, &st) == -1)
			return true;
	}
	return false;
}

bool game_module_t::sub_e9600(const char *from, const char *to)
{
	char dir[256];
	char path[256];

	_getcwd(dir, sizeof(dir));
	v_snprintf0(path, sizeof(path), "%s/duke/base/%s", dir, from);
	sub_e96f0(path, to);
	return true;
}

// Kind of a drive: 1 for a CD-ROM, 0 for another one, -1 when it does not exist.
int sub_e9660(const char *path)
{
	char root[4];
	unsigned int n = 0;
	const char *s = path;
	char *d = root;
	for (; n < 3 && *s; s++, d++) {
		n++;
		*d = *s;
		if (*d == ':')
			break;
	}
	root[n] = '\0';
	switch (GetDriveType(root)) {
	case DRIVE_UNKNOWN:
		errno = ENOENT;
		return -1;
	case DRIVE_NO_ROOT_DIR:
		errno = ENOENT;
		return -1;
	case DRIVE_CDROM:
		return 1;
	}
	return 0;
}

unsigned long sub_e96c0(unsigned long size, char *drives)
{
	return GetLogicalDriveStrings(size, drives);
}

int sub_e96e0(const char *path, struct _stat *st)
{
	return _stat(path, st);
}

int sub_e96f0(const char *from, const char *to)
{
	return rename(from, to);
}

int sub_e9700(const char *root, char *name, unsigned long size)
{
	unsigned long serial, length, flags;
	char system[256];

	return GetVolumeInformation(root, name, size, &serial, &length, &flags, system, 255);
}
