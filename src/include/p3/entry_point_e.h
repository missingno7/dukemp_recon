#ifndef P3_ENTRY_POINT_E_H
#define P3_ENTRY_POINT_E_H
#include "world_e.h"

class entry_point_e : public world_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    entry_point_e *unk_a7c;  // 0xa7c
    axial_t dest_axial;  // 0xa80
    P3_API virtual void retransform(axial_t *);  // vslot 103
    P3_API virtual void retransform_dest(axial_t *, object_e *);  // vslot 104
    P3_API entry_point_e();
};

#endif
