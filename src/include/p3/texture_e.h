#ifndef P3_TEXTURE_E_H
#define P3_TEXTURE_E_H
#include "p3_entity.h"

class texture_e : public entity_t {  // layout unknown; base: ctor_call
public:
    P3_API virtual void update();  // vslot 64
    P3_API texture_e();
    P3_API virtual ~texture_e();
    P3_API virtual const char *get_default_name() { return "texture"; }
    P3_API virtual void handler();
};

#endif
