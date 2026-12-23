// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_14af50.h"
#include "game/gen/game_module_t.h"
#include "game/map_resources.h"
#include "plugins/p3_inl.h"
#include "p3/p3_system.h"

static vec3_t def_position(0.0f, 0.0f, 0.0f);

evalue_def_t class_14af50::evd_position = { &world_e::evd_path, "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };

class_14af50::class_14af50()
{
	type |= 0x10000;
	mass.physics = 0;
	world_server = 0;
	mass.steady = 1;
}

evalue_def_t *class_14af50::get_evalue_root()
{
	return &evd_position;
}

class_14af50::~class_14af50()
{
	if (mesh_item) {
		ci_unlock(mesh_item);
		ci_dec_refs(mesh_item);
	}
	if (lightmap_item) {
		ci_unlock(lightmap_item);
		ci_dec_refs(lightmap_item);
	}
	if (texture_item) {
		ci_unlock(texture_item);
		ci_dec_refs(texture_item);
	}
}

void class_14af50::pre_init()
{
	char name[256];
	object_e::pre_init();
	v_snprintf(name, sizeof(name), "%s/%s", path, "textures");
	texture_item = mm_get_resource_fld(name, this, create_texture_table);
	if (texture_item) {
		ci_get_mem_nofail(texture_item);
		ci_lock(texture_item);
	}
	v_snprintf(name, sizeof(name), "%s/%s", path, "mesh.gdt");
	mesh_item = mm_get_resource_fld(name, this, create_mesh_table);
	if (mesh_item) {
		ci_get_mem_nofail(mesh_item);
		ci_lock(mesh_item);
		mesh_item->name_hash++;
	}
	v_snprintf(name, sizeof(name), "%s/%s", path, "lightmap");
	lightmap_item = mm_get_resource_fld(name, this, create_lightmap);
	if (lightmap_item) {
		ci_get_mem_nofail(lightmap_item);
		ci_lock(lightmap_item);
		lightmap_item->name_hash++;
	}
	message("all neccessary data present");
}
