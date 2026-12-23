// Volume bounded by a tree of planes.
#define P3_API __declspec(dllexport)
#include "p3/area_e.h"
#include "p3/p3_memory.h"
#include "p3/if_ci.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>
#include "citem.h"

P3_API bool area_inside(bsp_entry_t *, const vec3_t &);

struct area_volume_t {  // file "avolume": bounds, then the tree
	vec3_t min;
	vec3_t max;
};

static int def_resource = -1;

evalue_def_t area_e::evd_resource = {
	world_e::last_evalue_def(), "resource", 0, &def_resource, ET_INT, 8, sizeof(int), -1, offsetof(area_e, resource), -1, -1, NULL,
	ME_INT, NULL
};

area_e::area_e()
{
	type |= 0x20;
	unk_a84 = 0;
	mass.physics = false;
	bsp_item = NULL;
	run_level = 1;
	resource = -1;
}

evalue_def_t *area_e::get_evalue_root()
{
	return &evd_resource;
}

area_e::~area_e()
{
	if (bsp_item)
		ci_dec_refs(bsp_item);
}

void area_e::pre_init()
{
	object_e::pre_init();
	bsp_item = load_item("avolume");
	if (bsp_item)
		message("<%s> all neccessary data present", path);
}

bool area_e::inside(const vec3_t &p)
{
	bsp_entry_t *bsp = get_bsp();
	if (bsp) {
		update_transforms();
		vec3_t l;
		mult_point_matrixf(&l, &p, &mass.axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		if (area_inside(bsp, l))
			return true;
	}
	return false;
}

bool area_e::ref_inside(const vec3_t &p)
{
	bsp_entry_t *bsp = get_bsp();
	if (bsp) {
		if (area_ref_inside(bsp, p))
			return true;
	}
	return false;
}

float area_e::inside_dist(const vec3_t &, const vec3_t &)
{
	return 0.0f;
}

float area_e::inside_intensity(float)
{
	return 0.0f;
}

unsigned long area_e::inside_color(float)
{
	return 0xffffffff;
}

float area_e::ref_dist(const vec3_t &, const vec4_t &)
{
	return 0.0f;
}

float area_e::ref_inside_dist(const vec3_t &, const vec4_t &)
{
	return 0.0f;
}

void area_e::transform(matrix_t *)
{
}

void area_e::get_range(vec3_t *lo, vec3_t *hi)
{
	area_volume_t *v = (area_volume_t *)bsp_item->get_mem_fix();
	if (v) {
		*lo = v->min;
		*hi = v->max;
		bsp_item->unfix(1);
	} else {
		lo->reset();
		hi->reset();
	}
}

bsp_entry_t *area_e::get_bsp()
{
	area_volume_t *v = (area_volume_t *)bsp_item->get_mem_fix();
	if (v) {
		bsp_entry_t *bsp = (bsp_entry_t *)(v + 1);
		bsp_item->unfix(1);
		return bsp;
	}
	return NULL;
}

unsigned int area_e::edit_get_color()
{
	return 0xffa0a0a0;
}

void area_e::draw(const vec3_t &)
{
}
