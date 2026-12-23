#ifndef PRISM3D_MATERIAL_H
#define PRISM3D_MATERIAL_H
// Materials of surfaces. Function names: export table.
#include "prism3d/prism3d.h"
#include "p3/p3_entity.h"

P3_EXPORT int material_db_request();
P3_EXPORT void material_db_release();
P3_EXPORT const char *material_idx2name(unsigned short idx);
P3_EXPORT unsigned short material_name2idx(const char *name);
P3_EXPORT material_t *material_get_data(unsigned short idx);
P3_EXPORT void material_set_data(unsigned short idx, material_t *data);
P3_EXPORT void material_set_default_data(material_t *data);

#endif
