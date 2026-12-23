#ifndef P3_LOGIC_E_H
#define P3_LOGIC_E_H
#include "p3_entity.h"

class logic_e : public entity_t {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API logic_e();
    P3_API virtual const char *get_default_name() { return "logic"; }
};

#endif
