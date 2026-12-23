#ifndef P3_QUAT_H
#define P3_QUAT_H
#include "p3_bsphere.h"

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

#endif
