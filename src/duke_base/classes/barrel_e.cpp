// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/barrel_e.h"
#include "game/gen/class_134af0.h"
#include "game/gen/game_module_t.h"
#include "game/gen/free_light_e.h"
#include <memory.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

const char *classname_barrel = "barrel";

static const char *enum_barrel_type[] = { "Normal", (const char *)0, "Exploding", (const char *)1, "Glopp", (const char *)2, "Flaming", (const char *)3, 0 };
static int def_barrel_type = 0;

evalue_def_t barrel_e::evd_barrel_type = { class_134af0::last_evalue_def(), "barrel_type", 0, &def_barrel_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(barrel_e, field_bf8), -1, -1, 0, ME_INT, (void *)enum_barrel_type };

barrel_e::barrel_e()
{
	field_bf8 = def_barrel_type;
	light = 0;
	flicker_time = 0.0f;
	field_c10 = 1;
}

barrel_e::~barrel_e()
{
}

void barrel_e::init()
{
	class_134af0::init();
	sub_683d0(get_classname(), field_bf8);
	if (model_inst) {
		int part = skmod_get_part_index(model_inst, "flame");
		if (part > -1) {
			if (field_bf8 == 3) {
				skmod_set_shader_by_name(model_inst, "shaders/effects/flame.shd", part);
			} else {
				skmod_set_part_visible(model_inst, part, false);
			}
		}
	}
	if (field_bf8 == 3) {
		light = (free_light_e *)game_module->sub_e90e0(server, "scripts/proj/free_light.sc", 0);
		if (light) {
			light->mass.distance = 1.0f;
			light->mass.r_position.set(0.0f, 48.0f, 0.0f);
			light->set_transforms_dirty();
			light->mass.color.set(200.0f, 100.0f, 0.0f);
			light->mass.luminance = 255.0f;
			light->mass.enlight_object = 1;
			light->mass.cast_shadow = 0;
			light->mass.light_envelope = 0;
			possess(light);
		}
	}
	field_bf4 = 0;
	set_transforms_dirty();
}

void barrel_e::handler()
{
	float time = (float)server->loc_time;
	object_e::handler();
	if (light) {
		if (destroyed.value) {
			drop(light);
			srv_kill(light->server, light);
			light = 0;
			return;
		}
		if (time > flicker_time) {
			if (light->mass.scale == 0xffff) {
				light->mass.scale = 0xbfff;
				light->change++;
				flicker_time = (rand() % 50 * 0.001f + 0.03f) + time;
			} else {
				light->mass.scale = 0xffff;
				light->change++;
				flicker_time = (rand() % 10 * 0.01f + 0.1f) + time;
			}
		}
	}
}

void barrel_e::vf_144()
{
	switch (field_bf8) {
	case 0:
		vf_145(-1);
		class_134af0::vf_144();
		return;
	case 1:
		vf_145(1);
		break;
	case 2:
		vf_145(0);
		break;
	case 3:
		if (type == 1)
			vf_145(-1);
		else
			vf_145(0);
		break;
	}
	class_134af0::vf_144();
}

void barrel_e::edit_init()
{
	entity_base_t::edit_init();
	sub_68a50();
	field_bf4 = 0;
}

bool barrel_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	int kind = atoi(value);
	bool result = entity_base_t::edit_val_changed(name, index, value, old_value);
	if (!strncmp(name, "barrel_type", 11)) {
		if (kind == 0) {
			for (int i = contents_count - 1; i >= 0; i--) {
				if (contents[i] > 0) {
					if (i < contents_count - 1) {
						memcpy(&contents[i], &contents[i + 1], (contents_count - i - 1) * sizeof(int));
					}
					set_value_size("contents", contents_count - 1);
					result = true;
				}
			}
		} else {
			for (int i = contents_count - 1; i >= 0; i--) {
				if (contents[i] > 0) {
					if (i < contents_count - 1) {
						memcpy(&contents[i], &contents[i + 1], (contents_count - i - 1) * sizeof(int));
					}
					set_value_size("contents", contents_count - 1);
					result = true;
				}
			}
		}
	}
	if (!strncmp(name, "contents", 13)) {
		return true;
	}
	return result;
}

int barrel_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t, const vec3_t &)
{
	int command_count = 0;
	int point_count = 0;
	game_module->sub_e71f0(this, vec3_t(0.0f, 0.0f, 0.0f), commands, &command_count, points, &point_count, 0xffee0000);
	return command_count;
}
