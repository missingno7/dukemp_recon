#ifndef P3_SPAWNPOINT_E_H
#define P3_SPAWNPOINT_E_H
#include "p3_entity.h"

class spawnpoint_e : public object_e {  // layout unknown; class key unknown; base: ctor_call
public:
    P3_API spawnpoint_e();
    P3_API virtual const char *get_default_name() { return "spawn_point"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API static evalue_def_t evd_rotation;
    static evalue_def_t *last_evalue_def(void) { return &evd_rotation; }  // inferred: records of derived classes are initialised at run time
};

#endif
