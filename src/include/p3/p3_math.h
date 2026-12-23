#ifndef P3_MATH_H
#define P3_MATH_H
#include "p3_types.h"
#include <math.h>

// Component macros. Their existence and do/while(0) shape are visible in p3builder.exe (an unoptimized build); the names are ours.
#define V3_COPY(d, s)     { (d)[0] = (s)[0]; (d)[1] = (s)[1]; (d)[2] = (s)[2]; }
#define V3_ADD(d, a, b)   do { (d)[0] = (a)[0] + (b)[0]; (d)[1] = (a)[1] + (b)[1]; (d)[2] = (a)[2] + (b)[2]; } while (0)
#define V3_SUB(d, a, b)   do { (d)[0] = (a)[0] - (b)[0]; (d)[1] = (a)[1] - (b)[1]; (d)[2] = (a)[2] - (b)[2]; } while (0)
#define V3_SCALE(d, a, f) do { (d)[0] = (a)[0] * (f); (d)[1] = (a)[1] * (f); (d)[2] = (a)[2] * (f); } while (0)
#define V3_MUL(d, f)      do { (d)[0] *= f; (d)[1] *= f; (d)[2] *= f; } while (0)
#define V3_INC(d, s)      do { (d)[0] += (s)[0]; (d)[1] += (s)[1]; (d)[2] += (s)[2]; } while (0)
#define V3_DEC(d, s)      do { (d)[0] -= (s)[0]; (d)[1] -= (s)[1]; (d)[2] -= (s)[2]; } while (0)
#define V3_DOT(a, b)      ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#define V3_DIST2(a, b)    (((a)[0] - (b)[0]) * ((a)[0] - (b)[0]) + ((a)[1] - (b)[1]) * ((a)[1] - (b)[1]) + ((a)[2] - (b)[2]) * ((a)[2] - (b)[2]))

#define V_MIN(a, b)      ((float)(a) < (float)(b) ? (float)(a) : (float)(b))
#define V_MAX(a, b)      ((float)(a) > (float)(b) ? (float)(a) : (float)(b))

#define DEG2RAD(a) ((a) * 0.01745329251994f)
#define RAD2DEG(a) ((a) * 57.295777918682049)

#ifndef V_ABS
#define V_ABS(x) ((x) < 0 ? -(x) : (x))
#endif
class vec3_t;
class matrix_t;
// CPU dispatch pointers; signatures from their call sites in p3builder.exe.
extern "C" {
P3_API extern float (*sqrt_acc)(float);
P3_API extern float (*sqrt_rgh)(float);
P3_API extern float (*t_sin_d)(float);
P3_API extern float (*t_cos_d)(float);
P3_API extern void (__fastcall *vec3_cross)(vec3_t *, const vec3_t &, const vec3_t &);  // codeview
P3_API extern void (__fastcall *vec3_mag)(float *, const vec3_t &);  // codeview
P3_API extern void (__fastcall *vec3_rotate)(vec3_t *, const vec3_t &, const vec3_t &);
P3_API extern void (__fastcall *unit_matrix)(matrix_t *);
P3_API extern void (__fastcall *transpose_matrix)(matrix_t *);
P3_API extern void (__fastcall *rotate_matrix)(matrix_t *, const vec3_t &);
P3_API extern void (__fastcall *translate_matrix)(matrix_t *, const vec3_t &);
P3_API extern void (__fastcall *scale_matrix)(matrix_t *, const vec3_t &);
P3_API extern void (__fastcall *mult_matrix_matrix_no)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_matrix_matrix_lo)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_matrix_matrix_ro)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_point_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern void (__fastcall *mult_point_matrixf)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern void (__fastcall *mult_vector_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern void (__fastcall *mult_vector_matrixf)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);
// Signatures from their default targets in p3shared (p3d_init_cpu_trampoline).
P3_API extern float (*t_sin_r)(float);
P3_API extern float (*t_cos_r)(float);
P3_API extern void (*t_sincos_d)(float, float *, float *);
P3_API extern void (*t_sincos_r)(float, float *, float *);
P3_API extern float (*div_acc)(float, float);
P3_API extern float (*div_rgh)(float, float);
P3_API extern float (*recip_acc)(float);
P3_API extern float (*recip_rgh)(float);
P3_API extern void (__fastcall *vec3_mag_rgh)(float *, const vec3_t &);
P3_API extern int (__fastcall *vec3_cmp_mag)(const vec3_t &, const vec3_t &);
P3_API extern int (__fastcall *vec3_cmp)(const vec3_t &, const vec3_t &);
P3_API extern void (__fastcall *vec3_normalize_fast)(vec3_t *, const vec3_t &);
P3_API extern void (__fastcall *mult_sparse_matrix_matrix_no)(matrix_t *, const matrix_t &, const matrix_t &);
P3_API extern void (__fastcall *mult_point_matrix_z)(float *, const vec3_t *, const matrix_t *, int, int, int);
P3_API extern bool (__fastcall *matrix_get_inverse)(matrix_t *, const matrix_t &);
}

// Inline methods that no known code calls are marked `body ours': CodeView proves their names and that they are inline, nothing shows the bodies. Six stay without a body (saxis_length,
// xz_length, xz_dist, vec4_t::normalize and rotate_yaw, vec2_t::operator+): with all of them the compiler breaks register ties differently in 0x6a6e0,
// 0x86d00, 0xd0bc0 (duke_base) and 0x40b0, 0x6cb0 (prism3d). That shows a wrong body somewhere, not that these six were missing.
class vec3_t {  // size 0xc, CV 0x10d2
protected:
    float x;  // 0x0
    float y;  // 0x4
    float z;  // 0x8
public:
    float *dp() { return &x; }
    const float *dp() const { return &x; }
    vec3_t() {}
    vec3_t(float _x, float _y, float _z) { dp()[0] = _x; dp()[1] = _y; dp()[2] = _z; }
    const float &operator[](int i) const { return dp()[i]; }
    float &operator[](int i) { return dp()[i]; }
    vec3_t &operator=(const vec3_t &v) { V3_COPY(dp(), v.dp()); return *this; }
    vec3_t operator-(void) const { return vec3_t(-dp()[0], -dp()[1], -dp()[2]); }
    vec3_t operator-(const vec3_t &v) const { vec3_t r; V3_SUB(r.dp(), dp(), v.dp()); return r; }
    vec3_t operator*(float f) const { vec3_t r; V3_SCALE(r.dp(), dp(), f); return r; }
    vec3_t operator*(const vec3_t &) const;  // body: game/vec3_mult.h
    vec3_t operator/(float f) const { vec3_t r; V3_SCALE(r.dp(), dp(), 1.0f / f); return r; }  // body by analogy with operator/=
    vec3_t operator+(const vec3_t &v) const { vec3_t r; V3_ADD(r.dp(), dp(), v.dp()); return r; }
    float operator^(const vec3_t &v) const { return V3_DOT(dp(), v.dp()); }  // body inferred
    unsigned char equal(const vec3_t &v) const { return dp()[0] == v.dp()[0] && dp()[1] == v.dp()[1] && dp()[2] == v.dp()[2]; }  // bool? body ours
    unsigned char nequal(const vec3_t &v) const { return dp()[0] != v.dp()[0] || dp()[1] != v.dp()[1] || dp()[2] != v.dp()[2]; }  // bool? body ours
    unsigned char operator==(const vec3_t &v) const { return equal(v); }  // bool? body ours
    unsigned char operator!=(const vec3_t &v) const { return nequal(v); }  // bool? body ours
    vec3_t &operator+=(const vec3_t &v) { V3_INC(dp(), v.dp()); return *this; }
    vec3_t &operator-=(const vec3_t &v) { V3_DEC(dp(), v.dp()); return *this; }
    vec3_t &operator*=(const vec3_t &v) { do { dp()[0] *= v.dp()[0]; dp()[1] *= v.dp()[1]; dp()[2] *= v.dp()[2]; } while (0); return *this; }
    vec3_t &operator*=(float f) { V3_MUL(dp(), f); return *this; }
    vec3_t &operator/=(float f) { V3_MUL(dp(), (1.0f / f)); return *this; }
    vec3_t &set(float _x, float _y, float _z) { dp()[0] = _x; dp()[1] = _y; dp()[2] = _z; return *this; }
    vec3_t &reset() { set(0.0f, 0.0f, 0.0f); return *this; }
    vec3_t &add(const vec3_t &v) { V3_INC(dp(), v.dp()); return *this; }
    vec3_t &sub(const vec3_t &v) { V3_DEC(dp(), v.dp()); return *this; }
    vec3_t &mul(const float f) { V3_MUL(dp(), f); return *this; }
    vec3_t &mul(const vec3_t &v) { do { dp()[0] *= v.dp()[0]; dp()[1] *= v.dp()[1]; dp()[2] *= v.dp()[2]; } while (0); return *this; }
    vec3_t &div(const float f) { V3_MUL(dp(), (1.0f / f)); return *this; }
    vec3_t &addm(const vec3_t &a, const vec3_t &b) { V3_ADD(dp(), a.dp(), b.dp()); return *this; }
    vec3_t &subm(const vec3_t &a, const vec3_t &b) { V3_SUB(dp(), a.dp(), b.dp()); return *this; }
    vec3_t &mulm(const vec3_t &v, float f) { V3_SCALE(dp(), v.dp(), f); return *this; }  // body inferred
    vec3_t &mulm(const vec3_t &a, const vec3_t &b) { do { dp()[0] = a.dp()[0] * b.dp()[0]; dp()[1] = a.dp()[1] * b.dp()[1]; dp()[2] = a.dp()[2] * b.dp()[2]; } while (0); return *this; }
    vec3_t &divm(const vec3_t &v, float f) { V3_SCALE(dp(), v.dp(), 1.0f / f); return *this; }
    vec3_t &negate(void) { dp()[0] = -dp()[0]; dp()[1] = -dp()[1]; dp()[2] = -dp()[2]; return *this; }
    vec3_t &scaled_add(const vec3_t &v, float f) { do { dp()[0] += v.dp()[0] * f; dp()[1] += v.dp()[1] * f; dp()[2] += v.dp()[2] * f; } while (0); return *this; }
    vec3_t &scaled_addm(const vec3_t &a, const vec3_t &b, float f) { do { dp()[0] = a.dp()[0] + b.dp()[0] * f; dp()[1] = a.dp()[1] + b.dp()[1] * f; dp()[2] = a.dp()[2] + b.dp()[2] * f; } while (0); return *this; }
    vec3_t &scaled_sub(const vec3_t &v, float f) { do { dp()[0] -= v.dp()[0] * f; dp()[1] -= v.dp()[1] * f; dp()[2] -= v.dp()[2] * f; } while (0); return *this; }  // body ours
    vec3_t &scaled_subm(const vec3_t &a, const vec3_t &b, float f) { do { dp()[0] = a.dp()[0] - b.dp()[0] * f; dp()[1] = a.dp()[1] - b.dp()[1] * f; dp()[2] = a.dp()[2] - b.dp()[2] * f; } while (0); return *this; }  // body: copy at duke_base 0xefaf0
    vec3_t &cross_product(const vec3_t &a, const vec3_t &b) { vec3_cross(this, a, b); return *this; }
    vec3_t &normalize(void);
    vec3_t &normalize_fast(void) { vec3_normalize_fast(this, *this); return *this; }
    vec3_t &minimum(const vec3_t &v)
    {
        dp()[0] = V_MIN(dp()[0], v.dp()[0]);
        dp()[1] = V_MIN(dp()[1], v.dp()[1]);
        dp()[2] = V_MIN(dp()[2], v.dp()[2]);
        return *this;
    }
    vec3_t &maximum(const vec3_t &v)
    {
        dp()[0] = V_MAX(dp()[0], v.dp()[0]);
        dp()[1] = V_MAX(dp()[1], v.dp()[1]);
        dp()[2] = V_MAX(dp()[2], v.dp()[2]);
        return *this;
    }
    // Not the same bodies as minimum() and maximum(): of the eight spellings with x and dp()[0] only this one fits the map, and
    // it does not fit cd_mesh_t. Inlined copies:
    // duke_base 0xf0880 and 0xf01c0. Names and bodies are ours.
    vec3_t &lower(const vec3_t &v)
    {
        x = V_MIN(dp()[0], v.dp()[0]);
        y = V_MIN(dp()[1], v.dp()[1]);
        z = V_MIN(dp()[2], v.dp()[2]);
        return *this;
    }
    vec3_t &raise(const vec3_t &v)
    {
        x = V_MAX(dp()[0], v.dp()[0]);
        y = V_MAX(dp()[1], v.dp()[1]);
        z = V_MAX(dp()[2], v.dp()[2]);
        return *this;
    }
    float dist(const vec3_t &v) const { return (float)sqrt(V3_DIST2(dp(), v.dp())); }
    float dist_squared(const vec3_t &v) const 
    {
        return (dp()[0] - v.dp()[0]) * (dp()[0] - v.dp()[0]) + (dp()[1] - v.dp()[1]) * (dp()[1] - v.dp()[1])
            + (dp()[2] - v.dp()[2]) * (dp()[2] - v.dp()[2]);
    }
    vec3_t &lerp(const vec3_t &, const vec3_t &, float);
    void round(int n) { dp()[0] = (float)((int)(dp()[0] / n) * n); dp()[1] = (float)((int)(dp()[1] / n) * n); dp()[2] = (float)((int)(dp()[2] / n) * n); }  // body ours
    float length(void) const { return (float)sqrt(V3_DOT(dp(), dp())); }
    float length_squared(void) const { return V3_DOT(dp(), dp()); }
    float axis_length(void) const { float x = (float)fabs(dp()[0]), y = (float)fabs(dp()[1]), z = (float)fabs(dp()[2]); return V_MAX(V_MAX(x, y), z); }  // body ours
    float saxis_length(void) const;
    float axis_dist(const vec3_t &v) const { return (*this - v).axis_length(); }  // body ours
    float saxis_dist(const vec3_t &v) const { return (*this - v).saxis_length(); }  // body ours
    vec3_t &rotate_yaw(float a) { return rotate_yaw_rad(DEG2RAD(a)); }  // body inferred
    vec3_t &rotatem_yaw(const vec3_t &, float);
    vec3_t &rotate_yaw_rad(float a)  // body inferred (duke_base 0x1a6d0)
    {
        float s = t_sin_r(a);
        float c = t_cos_r(a);
        float t = dp()[0];
        dp()[0] = t * c - s * dp()[2];
        dp()[2] = dp()[2] * c + t * s;
        return *this;
    }
    vec3_t &rotatem_yaw_rad(const vec3_t &, float);
    float xz_length_squared(void) const { return dp()[0] * dp()[0] + dp()[2] * dp()[2]; }  // body ours
    float xz_dist_squared(const vec3_t &v) const { return (dp()[0] - v.dp()[0]) * (dp()[0] - v.dp()[0]) + (dp()[2] - v.dp()[2]) * (dp()[2] - v.dp()[2]); }  // body ours
    float xz_length(void) const;
    float xz_dist(const vec3_t &) const;
    P3_API void get_system(vec3_t *, vec3_t *);
    P3_API bool get_trivial_system(vec3_t *, vec3_t *);
    P3_API void get_nearest_axis(vec3_t *);
    P3_API vec3_t &rotate(const vec3_t &);
    P3_API vec3_t &rotatem(const vec3_t &, const vec3_t &);
    P3_API vec3_t &rotate_delta(const vec3_t &);
};

// Free helpers of the header. p3builder.exe has one copy per translation unit, so they are static; their names are ours.
// No parentheses around the whole sum: VC6 keeps a parenthesized sum in source order when it is inlined into an expression.
static __inline float vec3_dot(const vec3_t &a, const vec3_t &b) { return a.dp()[0] * b.dp()[0] + a.dp()[1] * b.dp()[1] + a.dp()[2] * b.dp()[2]; }
static __inline float vec3_length_squared(const vec3_t &v) { return vec3_dot(v, v); }
static __inline void vec3_sub(vec3_t *r, const vec3_t &a, const vec3_t &b)
{
    r->dp()[0] = a.dp()[0] - b.dp()[0];
    r->dp()[1] = a.dp()[1] - b.dp()[1];
    r->dp()[2] = a.dp()[2] - b.dp()[2];
}
static __inline float vec3_dist_squared(const vec3_t &a, const vec3_t &b)
{
    vec3_t d;
    vec3_sub(&d, a, b);
    return vec3_dot(d, d);
}
static __inline float vec3_dist(const vec3_t &a, const vec3_t &b)
{
    vec3_t d;
    float l;
    vec3_sub(&d, a, b);
    vec3_mag(&l, d);
    return l;
}
static __inline void vec3_normalize(vec3_t *v)
{
    float l = vec3_dot(*v, *v);
    if (l != 0.0f)
        v->mul(1.0f / (float)sqrt(l));
}

inline vec3_t &vec3_t::normalize(void) { vec3_normalize(this); return *this; }

class matrix_t {  // size 0x40, CV 0x1108
public:
    float data[16];  // 0x0
    float &operator[](const int i) { return data[i]; }
    P3_API matrix_t &operator*=(const matrix_t &);
    P3_API matrix_t operator*(const matrix_t &);
    const float &operator()(const int i, const int j) const { return data[i * 4 + j]; }
    float &operator()(const int i, const int j) { return data[i * 4 + j]; }
    P3_API void unify();
    P3_API void transpose();
    void create_inverse(const matrix_t &);
    P3_API void rotate(const vec3_t &);
    void rotate(float x, float y, float z) { rotate(vec3_t(x, y, z)); }
    P3_API void translate(const vec3_t &);
    void translate(float x, float y, float z) { translate(vec3_t(x, y, z)); }
    P3_API void scale(const vec3_t &);
    void scale(float x, float y, float z) { scale(vec3_t(x, y, z)); }
    P3_API void rtranslate(const vec3_t &);
    P3_API void rscale(const vec3_t &);
    P3_API void inv_rotate(const vec3_t &);
    P3_API void inv_translate(const vec3_t &);
    P3_API void inv_scale(const vec3_t &);
    P3_API void mult_point(vec3_t *p) const { mult_point_matrix(p, p, this, 1, sizeof(vec3_t), sizeof(vec3_t)); }
    P3_API void mult_point(vec3_t *r, const vec3_t &p) const { mult_point_matrix(r, &p, this, 1, sizeof(vec3_t), sizeof(vec3_t)); }
    P3_API void mult_vector(vec3_t *v) const { mult_vector_matrix(v, v, this, 1, sizeof(vec3_t), sizeof(vec3_t)); }
    P3_API void mult_vector(vec3_t *r, const vec3_t &v) const { mult_vector_matrix(r, &v, this, 1, sizeof(vec3_t), sizeof(vec3_t)); }
    void mult_left(const matrix_t &m) { mult_matrix_matrix_ro(this, m, *this); }
};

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

class quat_t {  // size 0x10, CV 0x1372
protected:
    float data[4];  // 0x0
    P3_API quat_t &operator+=(const quat_t &);
    P3_API quat_t &operator-=(const quat_t &);
public:
    quat_t() {}
    quat_t(float _x, float _y, float _z, float _w) { set(_x, _y, _z, _w); }
    quat_t(const vec3_t &axis, float angle) { set(axis, angle); }  // body inferred
    const float operator[](int i) const { return data[i]; }
    float &operator[](int i) { return data[i]; }
    quat_t &operator=(const quat_t &q) { data[0] = q[0]; data[1] = q[1]; data[2] = q[2]; data[3] = q[3]; return *this; }
    P3_API bool operator==(const quat_t &) const;
    unsigned char operator!=(const quat_t &q) const { return !(*this == q); }  // bool? body ours
    P3_API quat_t &operator/=(const quat_t &);
    P3_API quat_t &operator*=(const quat_t &);
    P3_API quat_t operator/(const quat_t &) const;
    P3_API quat_t operator*(const quat_t &) const;
    P3_API quat_t operator+(const quat_t &) const;
    P3_API quat_t operator-(const quat_t &) const;
    unsigned char is_zero(void) const { return data[0] == 0.0f && data[1] == 0.0f && data[2] == 0.0f && data[3] == 0.0f; }  // bool? body ours
    quat_t &set(float _x, float _y, float _z, float _w) { data[0] = _x; data[1] = _y; data[2] = _z; data[3] = _w; return *this; }
    P3_API quat_t &set(const vec3_t &, float);
    P3_API quat_t &set_ypr(const vec3_t &);
    P3_API quat_t &set_cartes(const vec3_t &);
    P3_API quat_t &set_matrix(const matrix_t &);
    P3_API quat_t &normalize();
    P3_API quat_t &invert();
    P3_API quat_t get_delta(const quat_t &);
    P3_API quat_t &rdiv(const quat_t &, const quat_t &);
    P3_API quat_t &rmul(const quat_t &, const quat_t &);
    P3_API quat_t &lmul(const quat_t &, const quat_t &);
    P3_API quat_t &slerp(const quat_t &, const quat_t &, float);
    P3_API quat_t &slerp_noinv(const quat_t &, const quat_t &, float);
    P3_API quat_t &squad(const quat_t &, const quat_t &, const quat_t &, const quat_t &, float);
    P3_API quat_t &spline(const quat_t &, const quat_t &, const quat_t &);
    P3_API quat_t &log(const quat_t &);
    P3_API quat_t &exp(const quat_t &);
    P3_API void get_ypr(vec3_t *);
    P3_API vec3_t get_ypr();
    P3_API void get_cartes(vec3_t *);
    P3_API vec3_t get_cartes();
    P3_API void get_matrix(matrix_t *) const;
    P3_API void get_imatrix(matrix_t *) const;
};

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

class rect_t {  // size 0x10, CV 0x147f
public:
    float l;  // 0x0
    float r;  // 0x4
    float t;  // 0x8
    float b;  // 0xc
    rect_t(void) {}
    rect_t(float _l, float _r, float _t, float _b) { l = _l; r = _r; t = _t; b = _b; }
    void unite(rect_t *other) { l = __min(l, other->l); b = __min(b, other->b); r = __max(r, other->r); t = __max(t, other->t); }
    float width(void) const { return (float)fabs(l - r); }
    float height(void) const { return (float)fabs(b - t); }
    unsigned char point_inside(float x, float y) const { return x >= l && x < r && y >= t && y < b; }  // bool? body ours
    rect_t &offset(float x, float y) { l += x; r += x; t += y; b += y; return *this; }
    void set(float _l, float _r, float _t, float _b) { l = _l; r = _r; t = _t; b = _b; }
    unsigned char clip(rect_t *); // bool?
};

class srect_t {  // size 0x8, CV 0x1507
public:
    unsigned short l;  // 0x0
    unsigned short t;  // 0x2
    unsigned short r;  // 0x4
    unsigned short b;  // 0x6
};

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

class vec2_t {  // size 0x8, CV 0x15fa
protected:
    float x;  // 0x0
    float y;  // 0x4
public:
    float *dp(void) { return &x; }
    const float *dp(void) const { return &x; }
    vec2_t(void) {}
    vec2_t(float _x, float _y) { dp()[0] = _x; dp()[1] = _y; }
    const float &operator[](int i) const { return dp()[i]; }
    float &operator[](int i) { return dp()[i]; }
    vec2_t &operator=(const vec2_t &v) { dp()[0] = v.dp()[0]; dp()[1] = v.dp()[1]; return *this; }
    vec2_t operator*(const float f) { return vec2_t(dp()[0] * f, dp()[1] * f); }  // body ours
    vec2_t operator+(const vec2_t &);
    vec2_t operator-(const vec2_t &v) { return vec2_t(dp()[0] - v.dp()[0], dp()[1] - v.dp()[1]); }  // body ours
    vec2_t &minimum(const vec2_t &);
    vec2_t &maximum(const vec2_t &);
    vec2_t &set(float _x, float _y) { dp()[0] = _x; dp()[1] = _y; return *this; }  // body inferred
    vec2_t &lerp(const vec2_t &a, const vec2_t &b, float f) { dp()[0] = a.dp()[0] + (b.dp()[0] - a.dp()[0]) * f; dp()[1] = a.dp()[1] + (b.dp()[1] - a.dp()[1]) * f; return *this; }  // body ours
};

class region_t {  // size 0x14, CV 0x17b2
    int dirty;  // 0x0
public:
    float t;  // 0x4
    float b;  // 0x8
    float l;  // 0xc
    float r;  // 0x10
    void reset(void);
    void merge(region_t *);
    void update(float, float);
    int clip(float, float, float, float);
};

class randomizer_t {  // class key unknown; field from src/p3shared/random.cpp, name inferred
public:
    P3_API virtual void seed(unsigned int);  // vslot 0
    P3_API virtual float rand();  // vslot 1
    P3_API randomizer_t();
    int value;  // 0x4
};

P3_API float area_dist(bsp_entry_t *, const vec3_t &, const vec3_t &);
P3_API bool area_inside(bsp_entry_t *, const vec3_t &);
P3_API bool area_ref_inside(bsp_entry_t *, const vec3_t &);
P3_API void area_transform(bsp_entry_t *, matrix_t *);
P3_API void axis_importance(const vec3_t &, int *, int *, int *);
P3_API void axis_importance(const vec4_t &, int *, int *, int *);
P3_API void build_fast_sqrt();
P3_API void cartes_2_spheric(vec3_t *, const vec3_t &);
P3_API void cartes_2_ypr(vec3_t *, const vec3_t &);
P3_API bool compare_vpoint(const vec3_t &, const vec3_t &);
P3_API bool compare_vpoint(const vec3_t &, const vec3_t &, float);
P3_API float compute_edge_intersection_coef(const vec3_t &, const vec3_t &, const vec4_t &, float);
P3_API int compute_edge_plane_intersection(const vec3_t &, const vec3_t &, const vec4_t &, vec3_t *, float);
P3_API bool compute_edge_plane_intersection(const vec3_t &, const vec3_t &, const vec4_t &, vec3_t *, const vec3_t &, float);
P3_API bool compute_equation(const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, float);
P3_API bool compute_limited_plane_intersection(const vec3_t &, const vec3_t &, const vec4_t &, vec3_t *, const vec3_t &, float);
P3_API bool compute_limited_plane_intersection(const vec3_t &, const vec3_t &, const vec4_t &, vec3_t *, float);
P3_API void compute_limited_plane_intersection_c(const vec3_t &, const vec3_t &, const vec4_t &, vec3_t *, const vec3_t &, float);
P3_API void compute_mapping_vectors(vface_t *, vec3_t *, float, float, bool, bool, float, vec3_t *, vec3_t *, vec3_t *, vec3_t *, int *, int *, int *, int *, vec3_t *);
P3_API bool compute_triangle_intersection(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API bool construct_equation(const vec3_t &, const vec3_t &, vec4_t *);
P3_API double cos_2_sin(double);
P3_API void __fastcall create_rotation_matrix(matrix_t *, matrix_t *, const vec3_t &);
P3_API void __fastcall create_scale_matrix(matrix_t *, matrix_t *, const vec3_t &);
P3_API void __fastcall create_translation_matrix(matrix_t *, matrix_t *, const vec3_t &);
P3_API float determine_angle(float, float);
P3_API float get_2d_dist(const vec3_t &, const vec3_t &);
P3_API bool get_axis_aligned(const vec3_t &, vec3_t *, float);
P3_API float get_edge_dist(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API void get_edge_point(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API float get_edge_squaredist(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API float get_line_point_squaredist(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API float get_plane_dist(const vec3_t &, const vec4_t &);
P3_API void get_plane_equation(const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *);
P3_API void get_plane_normal_point(const vec3_t &, const vec4_t &, const vec3_t &, vec3_t *, float *);
P3_API void get_plane_normal_point(const vec3_t &, const vec4_t &, vec3_t *, float *);
P3_API void __fastcall matrix_rotate(matrix_t *, const vec3_t &);
P3_API void __fastcall matrix_scale(matrix_t *, const vec3_t &);
P3_API void __fastcall matrix_translate(matrix_t *, const vec3_t &);
P3_API bool min_max_separated(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &);
P3_API void __fastcall mult_matrix_matrix(matrix_t *, const matrix_t &, const matrix_t &);
P3_API void __fastcall mult_matrix_matrix_3x3(matrix_t *, const matrix_t &, const float *);
P3_API void __fastcall mult_weighted_parray(vec3_t *, const vec3_t *, const float *, const unsigned char *, const matrix_t *, unsigned int, unsigned int);
P3_API void __fastcall mult_weighted_varray(vec3_t *, const vec3_t *, const float *, const unsigned char *, const matrix_t *, unsigned int, unsigned int);
P3_API void __fastcall mult_zero_matrix(vec3_t *, const matrix_t &);
P3_API bool plane_intersection(const vec4_t &, const vec4_t &, const vec4_t &, vec3_t *, float);
P3_API void plane_point(vec3_t *, const vec4_t &);
P3_API bool planes_identical(const vec4_t &, const vec4_t &, float);
P3_API bool planes_reversed_identical(const vec4_t &, const vec4_t &, float);
P3_API bool planes_touch(const vec4_t &, const vec4_t &, float);
P3_API bool point_inside_triangle(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, int, int);
P3_API bool point_left(const vec3_t &, const vec4_t &, const vec3_t &);
P3_API bool point_left(const vec3_t &, const vec4_t &, const vec3_t &, float);
P3_API bool point_left(const vec3_t &, const vec4_t &);
P3_API bool point_left(const vec3_t &, const vec4_t &, float);
P3_API bool point_left_inv(const vec3_t &, const vec4_t &, const vec3_t &, float);
P3_API bool point_left_inv(const vec3_t &, const vec4_t &, float, float);
P3_API float point_line_distance(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API float point_line_distance(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API float point_line_distance_squared(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API float point_line_distance_squared(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API int point_on_line_2d(const float &, const float &, const float &, const float &, const float &, const float &);
P3_API int point_on_line_xy(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API int point_on_line_xz(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API int point_on_line_zy(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API bool point_on_plane(const vec3_t &, const vec4_t &, const vec3_t &, float);
P3_API bool point_on_plane(const vec3_t &, const vec4_t &, float);
P3_API bool point_right(const vec3_t &, const vec4_t &, const vec3_t &);
P3_API bool point_right(const vec3_t &, const vec4_t &, const vec3_t &, float);
P3_API bool point_right(const vec3_t &, const vec4_t &);
P3_API bool point_right(const vec3_t &, const vec4_t &, float);
P3_API bool point_right_inv(const vec3_t &, const vec4_t &, const vec3_t &, float);
P3_API float point_segment_distance(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API float point_segment_distance(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API float point_segment_distance_squared(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API float point_segment_distance_squared(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API int point_side(const vec3_t &, const vec4_t &, const vec3_t &);
P3_API int point_side(const vec3_t &, const vec4_t &, const vec3_t &, float);
P3_API int point_side(const vec3_t &, const vec4_t &);
P3_API int point_side(const vec3_t &, const vec4_t &, float);
P3_API bool points_compute_equation(const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *, float);
P3_API void points_compute_normal(const vec3_t &, const vec3_t &, const vec3_t &, vec4_t *);
P3_API bool points_in_line(const vec3_t &, const vec3_t &, const vec3_t &);
P3_API float project_point_on_line(const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API void project_vector2vector(const vec3_t &, const vec3_t &, vec3_t *);
P3_API void project_vector(const vec3_t &, const vec3_t &, vec3_t *);
P3_API void reorder_equations(vec4_t *, vec4_t *, vec4_t *);
P3_API float round(float, int);
P3_API double sin_2_cos(double);
P3_API void sincos(double, double *, double *);
P3_API void smooth_curve(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, float, vec3_t *, vec3_t *);
P3_API bool solve_formulas(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, float *, float *, float *);
P3_API void spheric_2_cartes(vec3_t *, const vec3_t &);
P3_API void swap_planes(vec4_t *, vec4_t *);
P3_API void transform_plane(vec4_t *, const vec4_t &, const matrix_t &);
P3_API void transform_plane(vec4_t *, const matrix_t &);
P3_API void translate_plane(vec4_t *, const vec4_t &, const vec3_t &);
P3_API void translate_plane(vec4_t *, const vec3_t &);
P3_API bool triangle_interval_intersection(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API bool triangle_interval_intersection(const vec3_t &, const vec3_t &, const vec3_t &, const vec4_t &, const vec3_t &, const vec3_t &, vec3_t *);
P3_API bool triangle_triangle_intersection(const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &, const vec3_t &);
P3_API bool valid_point(const vec3_t &, float);
P3_API float vec3_angle(const vec3_t &, const vec3_t &);
P3_API float vec3_cos(const vec3_t &, const vec3_t &);
P3_API float vec3_cos_rgh(const vec3_t &, const vec3_t &);
P3_API float vec4_angle(const vec3_t &, const vec3_t &);
P3_API void vector_positive(vec3_t *);
P3_API void ypr_2_cartes(vec3_t *, const vec3_t &);
#endif
