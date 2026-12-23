#ifndef P3_FORCE_E_H
#define P3_FORCE_E_H
#include "p3_entity.h"

class force_e : public object_e {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API virtual float force(vec3_t *);  // vslot 94
    P3_API force_e();
};

#endif
