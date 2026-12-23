#ifndef P3_STARTPOS_E_H
#define P3_STARTPOS_E_H
#include "spawnpoint_e.h"

class startpos_e : public spawnpoint_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    bool deathmatch;  // 0xa14
    bool cooperative;  // 0xa15
    P3_API startpos_e();
    P3_API virtual ~startpos_e();
    P3_API virtual const char *get_default_name() { return "start_pos"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API static evalue_def_t evd_cooperative;
    P3_API static evalue_def_t evd_deathmatch;
};

P3_UNPROVEN(light_envelope_name);  // data, type unknown

#endif
