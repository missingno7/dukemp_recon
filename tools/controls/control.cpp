// Fixed input for tools/negctl.py. Not part of the reconstruction.
#include <math.h>
class matrix_t;
class __declspec(dllexport) vec3_t { public: float x, y, z; };
typedef void (__fastcall *mult_array_f)(vec3_t *dst, const vec3_t *src, const matrix_t *m, int count, int dst_stride, int src_stride);
extern "C" { extern mult_array_f mult_point_matrix, mult_vector_matrix; }
class __declspec(dllexport) matrix_t { public: void mult_point(vec3_t *v) const; void mult_vector(vec3_t *dst, const vec3_t &src) const; };
class __declspec(dllexport) quat_t { public: float x, y, z, w; quat_t &invert(); quat_t &normalize(); };
class __declspec(dllexport) bsphere_t { public: vec3_t center; float r, r2; void expand(); };
struct def_entry_t { char key[0x40]; const char *value; void *udata; };
class __declspec(dllexport) def_obj_t { public: void *get_udata(const char *key, int idx); def_entry_t *find(const char *key, int idx); };

void bsphere_t::expand() { r *= 1.01f; r2 = r * r; }
quat_t &quat_t::invert() { x = -x; y = -y; z = -z; return *this; }
quat_t &quat_t::normalize() { float l = sqrtf(x * x + y * y + z * z + w * w); if (l > 0.f) { l = 1.f / l; x *= l; y *= l; z *= l; w *= l; } return *this; }
void *def_obj_t::get_udata(const char *key, int idx) { def_entry_t *e = find(key, idx); if (e) return e->udata; return 0; }
void matrix_t::mult_point(vec3_t *v) const { mult_point_matrix(v, v, this, 1, sizeof(vec3_t), sizeof(vec3_t)); }
void matrix_t::mult_vector(vec3_t *dst, const vec3_t &src) const { mult_vector_matrix(dst, &src, this, 1, sizeof(vec3_t), sizeof(vec3_t)); }
