#include "p3/p3_math.h"

// Unit normals addressed by pmd_packed_data_t::normal
vec3_t normals_table[256];

#define PI2      6.28318530718f
#define PI_HALF  1.57079632679f

int generate_normals(void)
{
	vec3_t pt;
	float z, phi;
	int cnt;
	int n = 0;

	normals_table[n++].set(0.0f, 1.0f, 0.0f);
	normals_table[n++].set(0.0f, -1.0f, 0.0f);

	z = 0.0f;
	for (phi = 0.0f; phi < PI2; phi += PI2 / 24) {
		pt[0] = sin(phi) * cos(z);
		pt[2] = cos(phi) * cos(z);
		pt[1] = sin(z);
		normals_table[n++] = pt;
		if (n >= 255)
			return 1;
	}

	for (cnt = 1; cnt <= 6; cnt++) {
		z = sin(cnt * (PI2 / 28));
		for (phi = 0.0f; phi < PI2; phi += PI2 / 24) {
			pt[0] = sin(phi) * cos(z);
			pt[2] = cos(phi) * cos(z);
			pt[1] = sin(z);
			normals_table[n++] = pt;
			if (n >= 255)
				return 1;
		}
	}

	for (cnt = -1; cnt > -3; cnt--) {
		z = sin(cnt * PI_HALF * (2.0 / 9.0));
		for (phi = 0.0f; phi < PI2; phi += PI2 / 24) {
			pt[0] = sin(phi) * cos(z);
			pt[2] = cos(phi) * cos(z);
			pt[1] = sin(z);
			normals_table[n++] = pt;
			if (n >= 255)
				return 1;
		}
	}

	z = sin(-3 * PI_HALF * (2.0 / 9.0));
	for (phi = 0.0f; phi < PI2; phi += PI2 / 17) {
		pt[0] = sin(phi) * cos(z);
		pt[2] = cos(phi) * cos(z);
		pt[1] = sin(z);
		normals_table[n++] = pt;
		if (n >= 255)
			return 1;
	}

	z = sin(-4 * PI_HALF * (2.0 / 9.0));
	for (phi = 0.0f; phi < PI2; phi += PI2 / 10) {
		pt[0] = sin(phi) * cos(z);
		pt[2] = cos(phi) * cos(z);
		pt[1] = sin(z);
		normals_table[n++] = pt;
		if (n >= 255)
			return 1;
	}

	return 1;
}

int find_best_index(vec3_t *vector)
{
	int best_index = 0;
	double best_delta = -1.0;

	for (int i = 0; i < 256; i++) {
		double delta = *vector ^ normals_table[i];
		if (delta > best_delta) {
			best_delta = delta;
			best_index = i;
		}
	}
	return best_index;
}

int get_normal_vector(unsigned int index, vec3_t *vector)
{
	*vector = normals_table[index];
	return 1;
}
