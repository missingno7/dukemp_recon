// Vectors and matrices of the library: plain arrays, rows of three in a matrix. Class names are ours; the original ones are unknown.
#ifndef GRANNY_VECTOR_TYPES_H
#define GRANNY_VECTOR_TYPES_H
#include "granny/geometry_constants.h"

struct vector3 { real32 E[3]; };
struct quaternion {
	real32 E[4];
	real32 &operator[](int Index) { return E[Index]; }
	real32 const &operator[](int Index) const { return E[Index]; }
};
struct matrix3 {
	real32 E[3][3];
	real32 *operator[](int Row) { return E[Row]; }
	real32 const *operator[](int Row) const { return E[Row]; }
};

#endif
