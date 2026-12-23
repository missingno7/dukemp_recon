#ifndef P3_BBOX_H
#define P3_BBOX_H
#include "p3_rect.h"

class bbox_t {  // size 0x1b0, CV 0x154c
public:
    vec3_t min;  // 0x0
    vec3_t max;  // 0xc
    vec3_t t_min;  // 0x18
    vec3_t t_max;  // 0x24
    vec3_t points[8];  // 0x30
    vec3_t transformed[8];  // 0x90
    struct planes {  // size 0x20, CV 0x1540
        vec4_t orig;  // 0x0
        vec4_t value;  // 0x10
        // compiler generated: planes, operator=
    };
    planes planes[6];  // 0xf0
    P3_API void set(const vec3_t &, const vec3_t &);
    P3_API void set(float, float, float, float, float, float);
    P3_API void resize(const vec3_t &);
    P3_API void expand();
    P3_API void transform(matrix_t *);
    P3_API void transform_base(matrix_t *);
    P3_API bbox_t &operator=(bbox_t &);
    P3_API bool inside(vec3_t &);
    P3_API bool inside_trans(vec3_t &);
    P3_API bool overlap(bbox_t *);
    P3_API bool overlap_trans(bbox_t *);
    P3_API bool intersect(bbox_t *);
    P3_API bool intersect_trans(bbox_t *);
    // compiler generated: bbox_t
};

#endif
