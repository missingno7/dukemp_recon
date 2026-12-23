#ifndef P3_PARTICLE_E_H
#define P3_PARTICLE_E_H
#include "p3_entity.h"

class particle_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    char bitmap[64];  // 0xa14
    float x_scale;  // 0xa54
    float y_scale;  // 0xa58
    int max_particles;  // 0xa5c
    c_item_t *item;  // 0xa60
    int count;  // 0xa64
    particle_t *particles;  // 0xa68, max_particles nodes followed by as many sprites
    particle_t *used;  // 0xa6c
    particle_t *unused;  // 0xa70
    sprite_t *sprites;  // 0xa74
    P3_API virtual void react();  // vslot 94
    P3_API particle_e();
    P3_API virtual ~particle_e();
    P3_API virtual void destroy();
    P3_API virtual void draw(const vec3_t &);
    P3_API void free_particle(particle_t *);
    P3_API virtual const char *get_default_name() { return "particle"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API particle_t *get_particle();
    P3_API virtual void handler();
    P3_API virtual void init();
    P3_API virtual void physics();
    P3_API static evalue_def_t evd_bitmap;
    P3_API static evalue_def_t evd_max_particles;
    P3_API static evalue_def_t evd_x_scale;
    P3_API static evalue_def_t evd_y_scale;
};

#endif
