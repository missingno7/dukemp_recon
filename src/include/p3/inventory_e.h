#ifndef P3_INVENTORY_E_H
#define P3_INVENTORY_E_H
#include "p3_entity.h"

class inventory_e : public object_e {  // layout: member code; field names from the evalue records, otherwise inferred
public:
    int unk_a14;  // 0xa14
    int unk_a18;  // 0xa18
    int unk_a1c;  // 0xa1c
    int unk_a20;  // 0xa20
    int unk_a24;  // 0xa24
    P3_API virtual void desktop_draw();  // vslot 94
    P3_API virtual void use(unsigned long);  // vslot 95
    P3_API inventory_e();
    P3_API virtual void draw(const vec3_t &);
    P3_API virtual const char *get_classname();
};

#endif
