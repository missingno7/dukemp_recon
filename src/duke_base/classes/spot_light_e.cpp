// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/spot_light_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "p3/if_rend.h"
#include <stddef.h>

static const bool def_start_on = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t spot_light_e::evd_rotation = { &light_e::evd_separate_map, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t spot_light_e::evd_start_on = { &spot_light_e::evd_rotation, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, offsetof(spot_light_e, start_on), -1, -1, 0, ME_BOOL, 0 };

spot_light_e::spot_light_e()
{
	mass.attenuation = 6;
	mass.c_rotation = def_rotation;
	start_on = true;
	regp(&activate, "activate");
	activate.set_access(true);
	activate.set_type((pin_type_t)0);
}

void spot_light_e::store_user_state(void *a1)
{
	entity_t::store_user_state(a1);
	char v1 = activate.value;
	vfs_write(a1, &v1, 1);
}

void spot_light_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	char v1;
	vfs_read(a1, &v1, 1);
	activate.value = v1;
}

spot_light_e::~spot_light_e()
{
}

void spot_light_e::system()
{
	entity_t::system();
}

evalue_def_t *spot_light_e::get_evalue_root()
{
	return &evd_start_on;
}

const char *spot_light_e::get_classname()
{
	return "spot_light";
}

void spot_light_e::init()
{
	light_e::init();
	activate.receive(sid, uid, start_on);
}

void spot_light_e::pre_draw()
{
	if (activate.value) {
		if (rend_sphere_visible(get_world_pos(), mass.bound_radius)) {
			rend_register_light(this, 1);
		}
	}
}

void spot_light_e::handler()
{
	light_e::handler();
	if (activate.value) {
		change++;
	}
}

// Called by luminate (near/108700.cpp); p3shared has the same body (r_ops.cpp).
inline unsigned long pack_light_color(float r, float g, float b)
{
	unsigned int ir = round_int(r);
	unsigned int ig = round_int(g);
	unsigned int ib = round_int(b);
	ir = __min(ir, 255);
	ig = __min(ig, 255);
	ib = __min(ib, 255);
	return (((ib << 8) | ig) << 8) | ir;
}
