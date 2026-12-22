// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_145ea0.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_system.h"
#include "plugins/p3_inl.h"
#include <stddef.h>

static const bool def_outside_lit = false;

evalue_def_t class_145ea0::evd_outside_lit = { &world_e::evd_path, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(class_145ea0, outside_lit), -1, -1, 0, ME_BOOL, 0 };

class_145ea0::class_145ea0()
{
	mass.physics = 0;
	outside_lit = false;
}

void class_145ea0::pre_init()
{
	char path[256];

	v_snprintf(path, sizeof(path), "%s/%s", this->path, "mesh.gdt");
	mesh_item = mm_get_resource_fld(path, this, create_mesh_table);
	if (mesh_item) {
		if (!ci_get_mem_nofail(mesh_item)) {
			ci_dec_refs(mesh_item);
			mesh_item = 0;
			server->signal((proc_signal_t)1);
			return;
		}
		ci_lock(mesh_item);
		mesh_item->name_hash++;
	}
	v_snprintf(path, sizeof(path), "%s/%s", this->path, "aabb.bsp");
	box_item = mm_get_resource_fld(path, this, create_box_tree);
	if (box_item && ci_get_mem_nofail(box_item))
		ci_lock(box_item);
	object_e::pre_init();
}
