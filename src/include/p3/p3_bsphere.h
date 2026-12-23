#ifndef P3_BSPHERE_H
#define P3_BSPHERE_H
#include "p3_vec4.h"

class bsphere_t {  // size 0x20, CV 0x12c6
public:
    vec3_t center;  // 0x0
    float radius;  // 0xc
    float radsqr;  // 0x10
    vec3_t t_center;  // 0x14
    P3_API void set(const vec3_t &, float);
    P3_API void resize(const vec3_t &);
    P3_API void resize(const vec3_t &, float);
    P3_API void transform(matrix_t *);
    P3_API void expand();
    P3_API bool overlap(bsphere_t *);
    unsigned char overlap_point(const vec3_t &); // bool?
    bool overlap_edge(const vec3_t &, const vec3_t &, const vec3_t *); // bool?
    bool overlap_edge(const vec3_t &, const vec3_t &, float, float *);  // body: prism3d/physics.h
    bool overlap_edge(const vec3_t &, const vec3_t &, float *);  // body: prism3d/physics.h
    // compiler generated: bsphere_t, operator=
};

#endif
