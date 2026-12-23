// Place where entities appear.
#define P3_API __declspec(dllexport)
#include "p3/spawnpoint_e.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>

static const vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t spawnpoint_e::evd_rotation = {
	object_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_POINT, 0x40, sizeof(vec3_t), -1, offsetof(spawnpoint_e, mass.q_rotation), -1, -1, NULL,
	ME_POINT, NULL
};

spawnpoint_e::spawnpoint_e()
{
	type |= 0x200;
}

evalue_def_t *spawnpoint_e::get_evalue_root()
{
	return &evd_rotation;
}
