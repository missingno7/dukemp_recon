#ifndef P3_AXIAL_H
#define P3_AXIAL_H
#include "p3_quat.h"

class axial_t {  // size 0x80, CV 0x13d5
public:
    matrix_t matrix;  // 0x0
    matrix_t inverse;  // 0x40
    P3_API axial_t();
    P3_API void unify();
    P3_API void set(const vec3_t &, const vec3_t &, const vec3_t &);
    P3_API void set_x(const vec3_t &);
    P3_API void set_y(const vec3_t &);
    P3_API void set_z(const vec3_t &);
    P3_API void rotate(const vec3_t &);
    P3_API void qrotate(const vec4_t &);
    P3_API void translate(const vec3_t &);
    P3_API void neg_translate(const vec3_t &);
    P3_API void scale(const vec3_t &);
    P3_API void mult(matrix_t *, matrix_t *);
    P3_API void mult_i(matrix_t *, matrix_t *);
};

#endif
