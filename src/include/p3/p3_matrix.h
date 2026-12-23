#ifndef P3_MATRIX_H
#define P3_MATRIX_H
#include "p3_vec3.h"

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

#endif
