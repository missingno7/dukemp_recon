// Vectors and matrices of the library: plain arrays, rows of three in a matrix. Class names are ours; the original ones are unknown.
#ifndef GRANNY_VECTOR_TYPES_H
#define GRANNY_VECTOR_TYPES_H
#include "granny/geometry_constants.h"

struct vector3 {
	real32 E[3];

	vector3() {}
	vector3(zero_tag const &);                                   // 0x13ac0
	vector3(real32 const &X, real32 const &Y, real32 const &Z);  // 0x1fa70
	real32 &operator[](int Index) { return E[Index]; }
	real32 const &operator[](int Index) const { return E[Index]; }
};

struct vector4 {
	real32 E[4];

	vector4() {}
	vector4(real32 const *Source);
	vector4(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W);
	real32 &operator[](int Index) { return E[Index]; }
	real32 const &operator[](int Index) const { return E[Index]; }
};

struct quaternion {
	real32 E[4];

	quaternion() {}
	quaternion(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W);        // 0x13a90
	real32 &operator[](int Index) { return E[Index]; }
	real32 const &operator[](int Index) const { return E[Index]; }
};

struct matrix3 {
	real32 E[3][3];

	matrix3() {}
	matrix3(identity_tag const &);                               // 0x164e0
	real32 *operator[](int Row) { return E[Row]; }
	real32 const *operator[](int Row) const { return E[Row]; }
};

inline vector3::vector3(zero_tag const &)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		E[Index] = 0.0f;
	}
}

inline vector3::vector3(real32 const &X, real32 const &Y, real32 const &Z)
{
	E[0] = X;
	E[1] = Y;
	E[2] = Z;
}

inline vector4::vector4(real32 const *Source)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		E[Index] = Source[Index];
	}
}

inline vector4::vector4(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W)
{
	E[0] = X;
	E[1] = Y;
	E[2] = Z;
	E[3] = W;
}

inline quaternion::quaternion(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W)
{
	E[0] = X;
	E[1] = Y;
	E[2] = Z;
	E[3] = W;
}

inline matrix3::matrix3(identity_tag const &)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			if (Row == Column) {
				E[Row][Column] = 1.0f;
			} else {
				E[Row][Column] = 0.0f;
			}
		}
	}
}

inline vector3 operator-(vector3 const &A, vector3 const &B)
{
	vector3 Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = A[Index] - B[Index];
	}
	return Result;
}

inline real32 Dot(vector3 const &A, vector3 const &B)
{
	real32 Result = A[0] * B[0];
	for (uint32 Index = 1; Index < 3; ++Index) {
		Result += A[Index] * B[Index];
	}
	return Result;
}

inline vector3 Cross(vector3 const &A, vector3 const &B)
{
	return vector3(A[1] * B[2] - A[2] * B[1], A[2] * B[0] - A[0] * B[2], A[0] * B[1] - A[1] * B[0]);
}

inline vector3 &operator*=(vector3 &A, real32 const &Scale)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		A[Index] *= Scale;
	}
	return A;
}

#endif
