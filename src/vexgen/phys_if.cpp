// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_phys.h"

extern "C" { bool (*phys_bound_collide)(entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *); }
extern "C" { bool (*phys_ray_collide)(entity_proc_t *, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *); }
extern "C" { colldesc_t * (*phys_bound_test)(entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *); }
extern "C" { colldesc_t * (*phys_ray_test)(entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *); }
extern "C" { void (*phys_ray_visible)(); }
extern "C" { void (*phys_simulate_step)(); }
extern "C" { vdatalist_t * (*phys_collide_history)(entity_proc_t *); }
extern "C" { void (*phys_reassure_touch)(); }
extern "C" { phys_constraint_t * (*phys_constraint_create)(entity_proc_t *, int, entity_t *, entity_t *); }
extern "C" { void (*phys_constraint_delete)(entity_proc_t *, phys_constraint_t *); }

void phys_if_init(void *handle)
{
	phys_bound_collide = (bool (*)(entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *))GetProcAddress((HMODULE)handle, "phys_bound_collide");
	phys_ray_collide = (bool (*)(entity_proc_t *, const vec3_t &, const vec3_t &, vec3_t *, tmatcher_t *, tmatcher_t *))GetProcAddress((HMODULE)handle, "phys_ray_collide");
	phys_bound_test = (colldesc_t * (*)(entity_proc_t *, const vec3_t &, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *))GetProcAddress((HMODULE)handle, "phys_bound_test");
	phys_ray_test = (colldesc_t * (*)(entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, tmatcher_t *))GetProcAddress((HMODULE)handle, "phys_ray_test");
	phys_ray_visible = (void (*)())GetProcAddress((HMODULE)handle, "phys_ray_visible");
	phys_ray_visible = (void (*)())GetProcAddress((HMODULE)handle, "phys_ray_visible");
	phys_simulate_step = (void (*)())GetProcAddress((HMODULE)handle, "phys_simulate_step");
	phys_collide_history = (vdatalist_t * (*)(entity_proc_t *))GetProcAddress((HMODULE)handle, "phys_collide_history");
	phys_reassure_touch = (void (*)())GetProcAddress((HMODULE)handle, "phys_reassure_touch");
	phys_constraint_create = (phys_constraint_t * (*)(entity_proc_t *, int, entity_t *, entity_t *))GetProcAddress((HMODULE)handle, "phys_constraint_create");
	phys_constraint_delete = (void (*)(entity_proc_t *, phys_constraint_t *))GetProcAddress((HMODULE)handle, "phys_constraint_delete");
}
