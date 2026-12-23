// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_light_e.h"
#include "p3/p3_entities.h"
#include "p3/if_rend.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_position(0.0f, 0.0f, 0.0f);
static vec3_t def_color(255.0f, 255.0f, 255.0f);
static float def_distance = 100.0f;

evalue_def_t ui_light_e::evd_position = { ui_view_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(ui_light_e, position), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_light_e::evd_color = { &ui_light_e::evd_position, "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, offsetof(ui_light_e, color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_light_e::evd_distance = { &ui_light_e::evd_color, "distance", 0, &def_distance, ET_REAL, 0x0, 4, -1, offsetof(ui_light_e, distance), -1, -1, 0, ME_REAL, 0 };

ui_light_e::ui_light_e()
{
	light = 0;
	position = def_position;
	color = def_color;
	distance = def_distance;
}

ui_light_e::~ui_light_e()
{
}

void ui_light_e::init()
{
	ui_view_e::init();
	light = (light_e *)game_module->sub_e9120(process_get("__ui_proc"), "plain_light", 0);
	if (light) {
		light->mass.r_position = position;
		light->mass.color = color;
		light->mass.distance = distance;
		light->init();
	}
}

void ui_light_e::vf_70()
{
	if (light) {
		vec3_t camera;
		rend_get_camera(&camera);
		if (light->have_pre_draw) {
			light->pre_draw();
		}
		light->draw(camera);
	}
}
