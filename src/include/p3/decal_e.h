#ifndef P3_DECAL_E_H
#define P3_DECAL_E_H
#include "p3_entity.h"

class decal_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    unsigned int type_class;  // 0xa14
    float die_time;  // 0xa18, negative: lives on
    char script[64];  // 0xa1c
    P3_API virtual void new_at(const colldesc_t *, void *, bool);  // vslot 94 (order within an identical-code group unknown)
    P3_API virtual void new_at_exact(const colldesc_t *, void *, bool);  // vslot 95 (order within an identical-code group unknown)
    P3_API virtual bool remove(int);  // vslot 96
    P3_API virtual int remove_from(tmatcher_t *);  // vslot 97
    P3_API virtual void die();  // vslot 98
    P3_API decal_e();
    P3_API virtual void destroy();
    P3_API virtual const char *get_classname();
    P3_API virtual const char *get_default_name() { return "decal_generic"; }
    P3_API virtual evalue_def_t *get_evalue_root();
    P3_API const char *get_script();
    P3_API virtual void handler();
    P3_API virtual void init();
    P3_API void set_script(const char *);
    P3_API static evalue_def_t evd_type_class;
};

#endif
