#ifndef P3_AREA_E_H
#define P3_AREA_E_H
#include "world_e.h"

class area_e : public world_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    c_item_t *bsp_item;  // 0xa7c
    int resource;  // 0xa80
    int unk_a84;  // 0xa84
    P3_API virtual float inside_dist(const vec3_t &, const vec3_t &);  // vslot 103 (order within an identical-code group unknown)
    P3_API virtual float inside_intensity(float);  // vslot 104
    P3_API virtual unsigned long inside_color(float);  // vslot 105
    P3_API virtual float ref_dist(const vec3_t &, const vec4_t &);  // vslot 106 (order within an identical-code group unknown)
    P3_API virtual float ref_inside_dist(const vec3_t &, const vec4_t &);  // vslot 107 (order within an identical-code group unknown)
    P3_API virtual void transform(matrix_t *);  // vslot 108
    P3_API virtual void get_range(vec3_t *, vec3_t *);  // vslot 109
    P3_API area_e();
    P3_API virtual ~area_e();
    P3_API virtual void draw(const vec3_t &);
    P3_API virtual unsigned int edit_get_color();
    P3_API bsp_entry_t *get_bsp();
    P3_API virtual const char *get_default_name() { return "area"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API bool inside(const vec3_t &);
    P3_API virtual void pre_init();
    P3_API bool ref_inside(const vec3_t &);
    P3_API static evalue_def_t evd_resource;
};

#endif
