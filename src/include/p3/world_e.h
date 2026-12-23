#ifndef P3_WORLD_E_H
#define P3_WORLD_E_H
#include "p3_entity.h"

class world_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    int unk_a14;  // 0xa14
    c_item_t *lightmap_item;  // 0xa18: lightmap
    c_item_t *visible_item;  // 0xa1c: vtree.bsp
    int unk_a20;  // 0xa20
    c_item_t *mesh_item;  // 0xa24: mesh.gdt
    c_item_t *unk_a28;  // 0xa28: textures
    c_item_t *box_item;  // 0xa2c: aabb.bsp
    int unk_a30;  // 0xa30
    int unk_a34;  // 0xa34
    char path[64];  // 0xa38
    bool unk_a78;  // 0xa78
    P3_API virtual const char *get_default_name() { return "world"; }
    P3_API virtual bool is_point();  // vslot 94
    P3_API virtual void stencil_portals();  // vslot 95 (order within an identical-code group unknown)
    P3_API virtual void build_visible(const vec3_t &);  // vslot 96 (order within an identical-code group unknown)
    P3_API virtual void dispose_visible();  // vslot 97 (order within an identical-code group unknown)
    P3_API virtual void vis_insert(object_e *);  // vslot 98 (order within an identical-code group unknown)
    P3_API virtual void vis_remove(object_e *);  // vslot 99 (order within an identical-code group unknown)
    P3_API virtual void vis_draw(const vec3_t &) {}  // vslot 100, inline: its copy stands behind get_default_name in area_e.cpp
    P3_API virtual bool visible(void *, unsigned int, const vec3_t *const );  // vslot 102 (order within an identical-code group unknown)
    P3_API virtual bool visible(const vec3_t &, unsigned int, const vec3_t *const );  // vslot 101 (order within an identical-code group unknown)
    P3_API world_e();
    P3_API virtual ~world_e();
    P3_API virtual void compute_bbox();
    P3_API virtual void compute_bsphere();
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API virtual void handler();
    P3_API c_item_t *load_item(const char *);
    P3_API static evalue_def_t evd_path;
    static evalue_def_t *last_evalue_def(void) { return &evd_path; }  // inferred: records of derived classes are initialised at run time
};

#endif
