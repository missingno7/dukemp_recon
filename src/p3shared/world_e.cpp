// Base of the entities with world geometry.
#define P3_API __declspec(dllexport)
#include "p3/world_e.h"
#include "p3/if_mm.h"
#include "p3/p3_system.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>

#define UNBOUNDED 3.37e38f  // our name

evalue_def_t world_e::evd_path = {
	object_e::last_evalue_def(), "path", 0, "", ET_FILE, 8, sizeof(((world_e *)0)->path), -1, offsetof(world_e, path), -1, -1, NULL,
	ME_STRING, NULL
};

world_e::world_e()
{
	type |= 0x100;
	path[0] = '\0';
	mass.r_position.reset();
	unk_a30 = 0;
	unk_a14 = 0;
	lightmap_item = 0;
	visible_item = 0;
	unk_a20 = 0;
	unk_a28 = 0;
	mesh_item = 0;
	box_item = 0;
	mass.physics = true;
	unk_a78 = true;
	unk_a34 = 0;
	mass.dimensions.reset();
	mass.steady = true;
	s_role = (ent_role_t)3;
	c_role = (ent_role_t)2;
}

evalue_def_t *world_e::get_evalue_root()
{
	return &evd_path;
}

world_e::~world_e()
{
}

c_item_t *world_e::load_item(const char *file)
{
	char name[256];
	v_snprintf(name, sizeof(name), "%s/%s", path, file);
	c_item_t *item = mm_precache(name);
	if (item)
		message("loading %-26s [\\gOK\\w], 0x%p", name, item);
	else
		message("loading %-26s [\\rFAILED\\w]", name);
	return item;
}

bool world_e::is_point()
{
	return false;
}

void world_e::stencil_portals()
{
}

void world_e::build_visible(const vec3_t &)
{
}

void world_e::dispose_visible()
{
}

void world_e::vis_insert(object_e *)
{
}

void world_e::vis_remove(object_e *)
{
}

void world_e::compute_bbox()
{
	mass.bbox.set(-UNBOUNDED, -UNBOUNDED, -UNBOUNDED, UNBOUNDED, UNBOUNDED, UNBOUNDED);
	mass.bbox.expand();
}

void world_e::compute_bsphere()
{
	mass.bsphere.set(vec3_t(0.0f, 0.0f, 0.0f), UNBOUNDED);
}

bool world_e::visible(const vec3_t &, unsigned int, const vec3_t *const)
{
	return true;
}

bool world_e::visible(void *, unsigned int, const vec3_t *const)
{
	return true;
}

void world_e::handler()
{
	object_e::handler();
}
