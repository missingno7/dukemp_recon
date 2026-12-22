// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/lens_flare_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_lens_flare = "lens_flare";

static float def_fov = 30.0f;
static float def_radius = 1.0f;
static bool def_start_active = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static bool def_infinite = false;
static bool def_directional = false;

evalue_def_t lens_flare_e::evd_shader = { &object_e::evd_useable, "shader", 0, "", ET_FILE, 0x2, 64, 4, 0xa14, -1, 0xa18, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t lens_flare_e::evd_blockedshader = { &lens_flare_e::evd_shader, "blockedshader", 0, "", ET_FILE, 0x0, 64, -1, offsetof(lens_flare_e, blockedshader), -1, -1, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t lens_flare_e::evd_rotation = { &lens_flare_e::evd_blockedshader, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t lens_flare_e::evd_infinite = { &lens_flare_e::evd_rotation, "infinite", 0, &def_infinite, ET_BOOL, 0x0, 1, -1, offsetof(lens_flare_e, infinite), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t lens_flare_e::evd_directional = { &lens_flare_e::evd_infinite, "directional", 0, &def_directional, ET_BOOL, 0x0, 1, -1, offsetof(lens_flare_e, directional), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t lens_flare_e::evd_fov = { &lens_flare_e::evd_directional, "fov", 0, &def_fov, ET_REAL, 0x0, 4, -1, offsetof(lens_flare_e, fov), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lens_flare_e::evd_radius = { &lens_flare_e::evd_fov, "radius", 0, &def_radius, ET_REAL, 0x0, 4, -1, offsetof(lens_flare_e, radius), -1, -1, 0, ME_REAL, 0 };
evalue_def_t lens_flare_e::evd_start_active = { &lens_flare_e::evd_radius, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(lens_flare_e, start_active), -1, -1, 0, ME_BOOL, 0 };

lens_flare_e::lens_flare_e()
{
	shader = 0;
	blockedshader[0] = 0;
	shader_count = 0;
	field_b14 = 0;
	field_b18 = 0;
	field_b1c = 0;
	field_b20 = 0;
	infinite = def_infinite;
	directional = def_directional;
	start_active = def_start_active;
	fov = def_fov;
	radius = def_radius;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	type |= 0x200000;
}

lens_flare_e::~lens_flare_e()
{
	mem_sys_free(shader);
}

void lens_flare_e::c_handler()
{
	entity_t::c_handler();
}
