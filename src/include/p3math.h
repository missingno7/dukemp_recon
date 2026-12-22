// Vector, quaternion and matrix types of p3shared. Class names, member function names and signatures: mangled exports.
// File name, data member names and inline helper names: ours unless pmd.dll debug information confirms them.
#ifndef P3MATH_H
#define P3MATH_H

#ifndef P3SHARED_API
#define P3SHARED_API __declspec(dllexport)
#endif

#define DEG2RAD(a) ((a) * 0.01745329251994f)

class matrix_t;

class vec3_t {
public:
	float x, y, z;
	vec3_t() {}
	vec3_t(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
	~vec3_t() {}
	void set(float _x, float _y, float _z) { x = _x; y = _y; z = _z; }
};

class vec4_t : public vec3_t {
public:
	float w;
	vec4_t() {}
	vec4_t(float _x, float _y, float _z, float _w) { x = _x; y = _y; z = _z; w = _w; }
};

class rect_t {
public:
	float l, r, t, b;
	rect_t() {}
	rect_t(float _l, float _r, float _t, float _b) { l = _l; r = _r; t = _t; b = _b; }
};

class matrix_t {
public:
	float m[4][4];
};

class quat_t {
public:
	float x, y, z, w;
	quat_t() {}
	float operator[](int i) const { return (&x)[i]; }	// by-value inline accessor proven by codegen (fld/fstp copies); spelling ours
	quat_t &operator=(const quat_t &q) { x = q[0]; y = q[1]; z = q[2]; w = q[3]; return *this; }
	P3SHARED_API quat_t &operator*=(const quat_t &q);
	P3SHARED_API quat_t &operator/=(const quat_t &q);
	P3SHARED_API quat_t operator/(const quat_t &q) const;
	P3SHARED_API quat_t operator*(const quat_t &q) const;
	P3SHARED_API bool operator==(const quat_t &q) const;
	P3SHARED_API quat_t operator+(const quat_t &q) const;
	P3SHARED_API quat_t operator-(const quat_t &q) const;
	P3SHARED_API quat_t &normalize();
	P3SHARED_API quat_t &invert();
	P3SHARED_API quat_t get_delta(const quat_t &q);
	P3SHARED_API quat_t &lmul(const quat_t &a, const quat_t &b);
	P3SHARED_API quat_t &rmul(const quat_t &a, const quat_t &b);
	P3SHARED_API quat_t &rdiv(const quat_t &a, const quat_t &b);
	P3SHARED_API quat_t &set(const vec3_t &axis, float angle);
	P3SHARED_API quat_t &set_ypr(const vec3_t &ypr);
	P3SHARED_API quat_t &set_cartes(const vec3_t &dir);
	P3SHARED_API quat_t &set_matrix(const matrix_t &m);
	P3SHARED_API void get_ypr(vec3_t *ypr);
	P3SHARED_API void get_cartes(vec3_t *dir);
	P3SHARED_API vec3_t get_ypr();
	P3SHARED_API vec3_t get_cartes();
	P3SHARED_API quat_t &log(const quat_t &q);
	P3SHARED_API quat_t &exp(const quat_t &q);
	P3SHARED_API quat_t &slerp(const quat_t &a, const quat_t &b, float t);
	P3SHARED_API quat_t &slerp_noinv(const quat_t &a, const quat_t &b, float t);
	P3SHARED_API quat_t &squad(const quat_t &a, const quat_t &b, const quat_t &ta, const quat_t &tb, float t);
	P3SHARED_API quat_t &spline(const quat_t &a, const quat_t &b, const quat_t &c);
	P3SHARED_API void get_matrix(matrix_t *m) const;
	P3SHARED_API void get_imatrix(matrix_t *m) const;
protected:
	P3SHARED_API quat_t &operator+=(const quat_t &q);
	P3SHARED_API quat_t &operator-=(const quat_t &q);
};

typedef void (__fastcall *mult_array_f)(vec3_t *dst, const vec3_t *src, const matrix_t *m, int count, int dst_stride, int src_stride);
extern "C" {
	extern P3SHARED_API mult_array_f mult_point_matrix;
	extern P3SHARED_API mult_array_f mult_vector_matrix;
}

P3SHARED_API void cartes_2_ypr(vec3_t *ypr, const vec3_t &dir);

#endif
