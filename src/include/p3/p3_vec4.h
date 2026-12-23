#ifndef P3_VEC4_H
#define P3_VEC4_H
#include "p3_matrix.h"

class vec4_t : public vec3_t {  // size 0x10, CV 0x1124
protected:
    float w;  // 0xc
public:
    float *dp(void) { return &x; }
    const float *dp(void) const { return &x; }
    vec4_t(void) {}
    vec4_t(float _x, float _y, float _z) { set(_x, _y, _z); }
    vec4_t(float _x, float _y, float _z, float _w) { set(_x, _y, _z, _w); }  // body inferred
    const float &operator[](int i) const { return dp()[i]; }
    float &operator[](int i) { return dp()[i]; }
    unsigned char operator==(const vec4_t &v) const { return equal4(v); }  // bool? body ours
    unsigned char operator!=(const vec4_t &v) const { return nequal4(v); }  // bool? body ours
    vec4_t &operator=(const vec4_t &v) { vec3_t::operator=(v); dp()[3] = v.dp()[3]; return *this; }
    vec4_t &operator=(const vec3_t &v) { vec3_t::operator=(v); return *this; }
    unsigned char equal4(const vec4_t &v) const { return dp()[0] == v.dp()[0] && dp()[1] == v.dp()[1] && dp()[2] == v.dp()[2] && dp()[3] == v.dp()[3]; }  // bool? body ours
    unsigned char nequal4(const vec4_t &v) const { return dp()[0] != v.dp()[0] || dp()[1] != v.dp()[1] || dp()[2] != v.dp()[2] || dp()[3] != v.dp()[3]; }  // bool? body ours
    float dot_wsub(const vec4_t &a, const vec4_t &b) { return a.dp()[0] * b.dp()[0] + a.dp()[1] * b.dp()[1] + a.dp()[2] * b.dp()[2] - a.dp()[3]; }  // body ours
    vec4_t &set(float _x, float _y, float _z) { vec3_t::set(_x, _y, _z); return *this; }  // body inferred
    vec4_t &set(float _x, float _y, float _z, float _w) { vec3_t::set(_x, _y, _z); dp()[3] = _w; return *this; }
    void invert(void) { dp()[0] = -dp()[0]; dp()[1] = -dp()[1]; dp()[2] = -dp()[2]; dp()[3] = -dp()[3]; }
    void project(void) { float f = 1.0f / dp()[3]; dp()[0] *= f; dp()[1] *= f; dp()[2] *= f; }  // body ours
    void form_plane(const vec4_t &);
    vec4_t &normalize(void);
    vec4_t &normalize_fast(void) { vec3_t::normalize_fast(); return *this; }  // body ours
    vec4_t build_plane(const vec4_t &, const vec4_t &);
    vec4_t &rotate(const vec4_t &);
    vec4_t &rotatem(const vec4_t &, const vec4_t &);
    vec4_t &rotate_yaw_rad(double);
    vec4_t &rotatem_yaw_rad(const vec4_t &, double);
    vec4_t &rotate_yaw(double);
    vec4_t &rotatem_yaw(const vec4_t &, double);
    void rotation_matrix(matrix_t *);
    unsigned char limited_intersection(vec4_t &, vec4_t &, vec4_t &); // bool?
};

static __inline float vec3_dot(const vec4_t &a, const vec4_t &b) { return V3_DOT(a.dp(), b.dp()); }  // plane normals only
static __inline float vec3_dot_abs(const vec3_t &a, const vec3_t &b)
{
    return (float)(fabs(a.dp()[0] * b.dp()[0]) + fabs(a.dp()[1] * b.dp()[1]) + fabs(a.dp()[2] * b.dp()[2]));
}
static __inline float vec3_dot_abs(const vec3_t &v, float f)
{
    return (float)(fabs(v.dp()[0] * f) + fabs(v.dp()[1] * f) + fabs(v.dp()[2] * f));
}
static __inline void vec4_negate(vec4_t *v)
{
    v->dp()[0] = -v->dp()[0];
    v->dp()[1] = -v->dp()[1];
    v->dp()[2] = -v->dp()[2];
    v->dp()[3] = -v->dp()[3];
}

#endif
