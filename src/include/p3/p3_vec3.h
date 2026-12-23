#ifndef P3_VEC3_H
#define P3_VEC3_H
#include "p3_cpu_ptr.h"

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
    vec3_t operator*(const vec3_t &) const;  // body: game/vec3_mult.h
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
    vec3_t operator-(void) const { return vec3_t(-dp()[0], -dp()[1], -dp()[2]); }
    vec3_t operator-(const vec3_t &v) const { vec3_t r; V3_SUB(r.dp(), dp(), v.dp()); return r; }
    vec3_t operator*(float f) const { vec3_t r; V3_SCALE(r.dp(), dp(), f); return r; }
    vec3_t operator/(float f) const { vec3_t r; V3_SCALE(r.dp(), dp(), 1.0f / f); return r; }  // body by analogy with operator/=
    vec3_t operator+(const vec3_t &v) const { vec3_t r; V3_ADD(r.dp(), dp(), v.dp()); return r; }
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

#endif
