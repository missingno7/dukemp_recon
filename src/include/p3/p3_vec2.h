#ifndef P3_VEC2_H
#define P3_VEC2_H
#include "p3_bbox.h"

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
