// Movement packets of a player. A header of its own: accel.cpp has no copy of the exported inline functions of matrix_t and of the hash tables.
#ifndef P3_ACCEL_H
#define P3_ACCEL_H
#include "p3_vec3.h"
#include "p3_list.h"

class accel_t {  // size 0x28, CV 0x127b
public:
    vec3_t movement_delta;  // 0x0
    vec3_t rotation;  // 0xc
    unsigned long action;  // 0x18
    bool finished;  // 0x1c
    bool sent;  // 0x1d
    float duration;  // 0x20
    unsigned long id;  // 0x24
    // compiler generated: accel_t, operator=
};

class accel_table_t {  // size 0x18, CV 0x132c
    unsigned long free_id;  // 0x0
public:
    unsigned long rcvd_id;  // 0x4
    P3_API accel_table_t();
    P3_API ~accel_table_t();
    P3_API void init_mm(bmem_manager *);
    P3_API void set(accel_t *);
    P3_API void truncate(unsigned long);
    P3_API void eval(vec3_t *, vec3_t *);
    P3_API void flush();
    vdatalist_t accel_table;  // 0x8
    // compiler generated: __vecDelDtor
};

#endif
