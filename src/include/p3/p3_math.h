#ifndef P3_MATH_H
#define P3_MATH_H
#include "p3_types.h"
#include <math.h>

// Component macros. Their existence and do/while(0) shape are visible in p3builder.exe (an unoptimized build); the names are ours.
#define V3_COPY(d, s)     { (d)[0] = (s)[0]; (d)[1] = (s)[1]; (d)[2] = (s)[2]; }
#define V3_ADD(d, a, b)   do { (d)[0] = (a)[0] + (b)[0]; (d)[1] = (a)[1] + (b)[1]; (d)[2] = (a)[2] + (b)[2]; } while (0)
#define V3_SUB(d, a, b)   do { (d)[0] = (a)[0] - (b)[0]; (d)[1] = (a)[1] - (b)[1]; (d)[2] = (a)[2] - (b)[2]; } while (0)
#define V3_SCALE(d, a, f) do { (d)[0] = (a)[0] * (f); (d)[1] = (a)[1] * (f); (d)[2] = (a)[2] * (f); } while (0)
#define V3_MUL(d, f)      do { (d)[0] *= (f); (d)[1] *= (f); (d)[2] *= (f); } while (0)

#define DEG2RAD(a) ((a) * 0.01745329251994f)

class vec3_t {  // size 0xc, CV 0x10d2
protected:
    float x;  // 0x0
    float y;  // 0x4
    float z;  // 0x8
public:
    float *dp() { return &x; }
    const float *dp() const { return &x; }
    vec3_t() {}
    vec3_t(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
    const float &operator[](int i) const { return dp()[i]; }
    float &operator[](int i) { return dp()[i]; }
    vec3_t &operator=(const vec3_t &v) { V3_COPY(dp(), v.dp()); return *this; }
    vec3_t operator-(void) const;
    vec3_t operator-(const vec3_t &v) const { vec3_t r; V3_SUB(r.dp(), dp(), v.dp()); return r; }
    vec3_t operator*(float f) const { vec3_t r; V3_SCALE(r.dp(), dp(), f); return r; }
    vec3_t operator*(const vec3_t &) const;
    vec3_t operator/(float) const;
    vec3_t operator+(const vec3_t &v) const { vec3_t r; V3_ADD(r.dp(), dp(), v.dp()); return r; }
    float operator^(const vec3_t &) const;
    unsigned char equal(const vec3_t &) const; // bool?
    unsigned char nequal(const vec3_t &) const; // bool?
    unsigned char operator==(const vec3_t &) const; // bool?
    unsigned char operator!=(const vec3_t &) const; // bool?
    vec3_t &operator+=(const vec3_t &);
    vec3_t &operator-=(const vec3_t &);
    vec3_t &operator*=(const vec3_t &);
    vec3_t &operator*=(float f) { V3_MUL(dp(), f); return *this; }
    vec3_t &operator/=(float);
    vec3_t &set(float _x, float _y, float _z) { dp()[0] = _x; dp()[1] = _y; dp()[2] = _z; return *this; }
    vec3_t &reset() { return set(0.0f, 0.0f, 0.0f); }
    vec3_t &add(const vec3_t &);
    vec3_t &sub(const vec3_t &);
    vec3_t &mul(const float);
    vec3_t &mul(const vec3_t &);
    vec3_t &div(const float);
    vec3_t &addm(const vec3_t &, const vec3_t &);
    vec3_t &subm(const vec3_t &, const vec3_t &);
    vec3_t &mulm(const vec3_t &, float);
    vec3_t &mulm(const vec3_t &, const vec3_t &);
    vec3_t &divm(const vec3_t &, float);
    vec3_t &negate(void);
    vec3_t &scaled_add(const vec3_t &, float);
    vec3_t &scaled_addm(const vec3_t &, const vec3_t &, float);
    vec3_t &scaled_sub(const vec3_t &, float);
    vec3_t &scaled_subm(const vec3_t &, const vec3_t &, float);
    vec3_t &cross_product(const vec3_t &, const vec3_t &);
    vec3_t &normalize(void);
    vec3_t &normalize_fast(void);
    vec3_t &minimum(const vec3_t &);
    vec3_t &maximum(const vec3_t &);
    float dist(const vec3_t &) const;
    float dist_squared(const vec3_t &) const;
    vec3_t &lerp(const vec3_t &, const vec3_t &, float);
    void round(int);
    float length(void) const;
    float length_squared(void) const;
    float axis_length(void) const;
    float saxis_length(void) const;
    float axis_dist(const vec3_t &) const;
    float saxis_dist(const vec3_t &) const;
    vec3_t &rotate_yaw(float);
    vec3_t &rotatem_yaw(const vec3_t &, float);
    vec3_t &rotate_yaw_rad(float);
    vec3_t &rotatem_yaw_rad(const vec3_t &, float);
    float xz_length_squared(void) const;
    float xz_dist_squared(const vec3_t &) const;
    float xz_length(void) const;
    float xz_dist(const vec3_t &) const;
    P3_API void get_system(vec3_t *, vec3_t *);
    P3_API bool get_trivial_system(vec3_t *, vec3_t *);
    P3_API void get_nearest_axis(vec3_t *);
    P3_API vec3_t &rotate(const vec3_t &);
    P3_API vec3_t &rotatem(const vec3_t &, const vec3_t &);
    P3_API vec3_t &rotate_delta(const vec3_t &);
};

class matrix_t {  // size 0x40, CV 0x1108
public:
    float data[16];  // 0x0
    float &operator[](const int);
    P3_API matrix_t &operator*=(const matrix_t &);
    P3_API matrix_t operator*(const matrix_t &);
    const float &operator()(const int, const int) const;
    float &operator()(const int, const int);
    P3_API void unify();
    P3_API void transpose();
    void create_inverse(const matrix_t &);
    P3_API void rotate(const vec3_t &);
    void rotate(float, float, float);
    P3_API void translate(const vec3_t &);
    void translate(float, float, float);
    P3_API void scale(const vec3_t &);
    void scale(float, float, float);
    P3_API void rtranslate(const vec3_t &);
    P3_API void rscale(const vec3_t &);
    P3_API void inv_rotate(const vec3_t &);
    P3_API void inv_translate(const vec3_t &);
    P3_API void inv_scale(const vec3_t &);
    P3_API void mult_point(vec3_t *) const;
    P3_API void mult_point(vec3_t *, const vec3_t &) const;
    P3_API void mult_vector(vec3_t *) const;
    P3_API void mult_vector(vec3_t *, const vec3_t &) const;
    void mult_left(const matrix_t &);
};

class vec4_t : public vec3_t {  // size 0x10, CV 0x1124
protected:
    float w;  // 0xc
public:
    float *dp(void);
    const float *dp(void) const;
    vec4_t(void);
    vec4_t(float, float, float);
    vec4_t(float, float, float, float);
    const float &operator[](int) const;
    float &operator[](int);
    unsigned char operator==(const vec4_t &) const; // bool?
    unsigned char operator!=(const vec4_t &) const; // bool?
    vec4_t &operator=(const vec4_t &);
    vec4_t &operator=(const vec3_t &);
    unsigned char equal4(const vec4_t &) const; // bool?
    unsigned char nequal4(const vec4_t &) const; // bool?
    float dot_wsub(const vec4_t &, const vec4_t &);
    vec4_t &set(float, float, float);
    vec4_t &set(float, float, float, float);
    void invert(void);
    void project(void);
    void form_plane(const vec4_t &);
    vec4_t &normalize(void);
    vec4_t &normalize_fast(void);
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
    unsigned char overlap_edge(const vec3_t &, const vec3_t &, const vec3_t *); // bool?
    unsigned char overlap_edge(const vec3_t &, const vec3_t &, float, float *); // bool?
    unsigned char overlap_edge(const vec3_t &, const vec3_t &, float *); // bool?
    // compiler generated: bsphere_t, operator=
};

class quat_t {  // size 0x10, CV 0x1372
protected:
    float data[4];  // 0x0
    P3_API quat_t &operator+=(const quat_t &);
    P3_API quat_t &operator-=(const quat_t &);
public:
    quat_t() {}
    quat_t(float, float, float, float);
    quat_t(const vec3_t &, float);
    const float operator[](int i) const { return data[i]; }
    float &operator[](int i) { return data[i]; }
    quat_t &operator=(const quat_t &q) { data[0] = q[0]; data[1] = q[1]; data[2] = q[2]; data[3] = q[3]; return *this; }
    P3_API bool operator==(const quat_t &) const;
    unsigned char operator!=(const quat_t &) const; // bool?
    P3_API quat_t &operator/=(const quat_t &);
    P3_API quat_t &operator*=(const quat_t &);
    P3_API quat_t operator/(const quat_t &) const;
    P3_API quat_t operator*(const quat_t &) const;
    P3_API quat_t operator+(const quat_t &) const;
    P3_API quat_t operator-(const quat_t &) const;
    unsigned char is_zero(void) const; // bool?
    quat_t &set(float, float, float, float);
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
    rect_t(void);
    rect_t(float, float, float, float);
    void unite(rect_t *);
    float width(void) const;
    float height(void) const;
    unsigned char point_inside(float, float) const; // bool?
    rect_t &offset(float, float);
    void set(float, float, float, float);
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
    float *dp(void);
    const float *dp(void) const;
    vec2_t(void);
    vec2_t(float, float);
    const float &operator[](int) const;
    float &operator[](int);
    vec2_t &operator=(const vec2_t &);
    vec2_t operator*(const float);
    vec2_t operator+(const vec2_t &);
    vec2_t operator-(const vec2_t &);
    vec2_t &minimum(const vec2_t &);
    vec2_t &maximum(const vec2_t &);
    vec2_t &set(float, float);
    vec2_t &lerp(const vec2_t &, const vec2_t &, float);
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

class randomizer_t {  // layout unknown; class key unknown
public:
    P3_API virtual void seed(unsigned int);  // vslot 0
    P3_API virtual float rand();  // vslot 1
    P3_API randomizer_t();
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
P3_UNPROVEN(div_acc);  // function pointer, signature unknown
P3_UNPROVEN(div_rgh);  // function pointer, signature unknown
P3_UNPROVEN(matrix_get_inverse);  // function pointer, signature unknown
P3_UNPROVEN(mult_matrix_matrix_lo);  // function pointer, signature unknown
P3_UNPROVEN(mult_matrix_matrix_no);  // function pointer, signature unknown
P3_UNPROVEN(mult_matrix_matrix_ro);  // function pointer, signature unknown
extern "C" P3_API void (__fastcall *mult_point_matrix)(vec3_t *, const vec3_t *, const matrix_t *, int, int, int);  // signature from its call sites
P3_UNPROVEN(mult_point_matrix_z);  // function pointer, signature unknown
P3_UNPROVEN(mult_point_matrixf);  // function pointer, signature unknown
P3_UNPROVEN(mult_sparse_matrix_matrix_no);  // function pointer, signature unknown
P3_UNPROVEN(mult_vector_matrix);  // function pointer, signature unknown
P3_UNPROVEN(mult_vector_matrixf);  // function pointer, signature unknown
P3_UNPROVEN(recip_acc);  // function pointer, signature unknown
P3_UNPROVEN(recip_rgh);  // function pointer, signature unknown
P3_UNPROVEN(rotate_matrix);  // function pointer, signature unknown
P3_UNPROVEN(scale_matrix);  // function pointer, signature unknown
P3_UNPROVEN(sqrt_acc);  // function pointer, signature unknown
P3_UNPROVEN(sqrt_rgh);  // function pointer, signature unknown
P3_UNPROVEN(t_cos_d);  // function pointer, signature unknown
P3_UNPROVEN(t_cos_r);  // function pointer, signature unknown
P3_UNPROVEN(t_sin_d);  // function pointer, signature unknown
P3_UNPROVEN(t_sin_r);  // function pointer, signature unknown
P3_UNPROVEN(t_sincos_d);  // function pointer, signature unknown
P3_UNPROVEN(t_sincos_r);  // function pointer, signature unknown
P3_UNPROVEN(translate_matrix);  // function pointer, signature unknown
P3_UNPROVEN(transpose_matrix);  // function pointer, signature unknown
P3_UNPROVEN(unit_matrix);  // function pointer, signature unknown
P3_UNPROVEN(vec3_cmp);  // function pointer, signature unknown
P3_UNPROVEN(vec3_cmp_mag);  // function pointer, signature unknown
extern "C" P3_API void (__fastcall *vec3_cross)(vec3_t *, const vec3_t &, const vec3_t &);  // codeview
extern "C" P3_API void (__fastcall *vec3_mag)(float *, const vec3_t &);  // codeview
P3_UNPROVEN(vec3_mag_rgh);  // function pointer, signature unknown
P3_UNPROVEN(vec3_normalize_fast);  // function pointer, signature unknown
P3_UNPROVEN(vec3_rotate);  // function pointer, signature unknown
#endif
