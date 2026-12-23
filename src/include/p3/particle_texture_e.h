#ifndef P3_PARTICLE_TEXTURE_E_H
#define P3_PARTICLE_TEXTURE_E_H
#include "texture_e.h"

class particle_texture_e : public texture_e {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual long add_particle(float, float);  // vslot 65
    P3_API virtual void clear_particles();  // vslot 66
    P3_API particle_texture_e();
    P3_API virtual ~particle_texture_e();
    P3_API virtual void handler();
};

#endif
