// Vectors and matrices of the library: plain arrays, rows of three in a matrix. Class names are ours; the original ones are unknown.
#ifndef GRANNY_VECTOR_TYPES_H
#define GRANNY_VECTOR_TYPES_H
#include "granny/geometry_constants.h"

struct vector3 {
	real32 E[3];

	vector3() {}
	vector3(real32 const *Source);
	vector3(zero_tag const &);                                   // 0x13ac0
	vector3(real32 const &X, real32 const &Y, real32 const &Z);  // 0x1fa70
	vector3 &operator*=(real32 const &Scale);                    // 0x1fb10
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
	quaternion(zero_tag const &);                                // 0x3b8f0
	quaternion(real32 const *Source);
	quaternion(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W);        // 0x13a90
	quaternion &operator*=(real32 const &Scale);
	real32 &operator[](int Index) { return E[Index]; }
	real32 const &operator[](int Index) const { return E[Index]; }
};

struct matrix3 {
	real32 E[3][3];

	matrix3() {}
	matrix3(identity_tag const &);                               // 0x164e0
	matrix3(real32 const *Source);
	matrix3(vector3 const *Rows)
	{
		for (uint32 Row = 0; Row < 3; ++Row) {
			(vector3 &)E[Row] = Rows[Row];
		}
	}
	real32 *operator[](int Row) { return E[Row]; }
	real32 const *operator[](int Row) const { return E[Row]; }
};

inline vector3::vector3(real32 const *Source)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		(*this)[Index] = Source[Index];
	}
}

inline vector3::vector3(zero_tag const &)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		(*this)[Index] = 0.0f;
	}
}

inline vector3::vector3(real32 const &X, real32 const &Y, real32 const &Z)
{
	(*this)[0] = X;
	(*this)[1] = Y;
	(*this)[2] = Z;
}

inline vector4::vector4(real32 const *Source)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] = Source[Index];
	}
}

inline vector4::vector4(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W)
{
	(*this)[0] = X;
	(*this)[1] = Y;
	(*this)[2] = Z;
	(*this)[3] = W;
}

inline quaternion::quaternion(zero_tag const &)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] = 0.0f;
	}
}

inline quaternion::quaternion(real32 const *Source)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] = Source[Index];
	}
}

inline quaternion::quaternion(real32 const &X, real32 const &Y, real32 const &Z, real32 const &W)
{
	(*this)[0] = X;
	(*this)[1] = Y;
	(*this)[2] = Z;
	(*this)[3] = W;
}

inline matrix3::matrix3(identity_tag const &)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			if (Row == Column) {
				(*this)[Row][Column] = 1.0f;
			} else {
				(*this)[Row][Column] = 0.0f;
			}
		}
	}
}

inline matrix3::matrix3(real32 const *Source)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			(*this)[Row][Column] = *Source++;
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

inline vector3 operator-(vector3 const &A)                              // 0x16d00
{
	vector3 Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = -A[Index];
	}
	return Result;
}

inline vector3 operator+(vector3 const &A, vector3 const &B)                              // 0x1e6d0
{
	vector3 Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = A[Index] + B[Index];
	}
	return Result;
}

inline vector3 operator*(vector3 const &A, real32 const &Scale)                              // 0x1e720
{
	vector3 Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = A[Index] * Scale;
	}
	return Result;
}

inline vector3 operator*(real32 const &Scale, vector3 const &A)
{
	return A * Scale;
}

inline matrix3 Multiply(matrix3 const &A, matrix3 const &B)                              // 0x16c70
{
	matrix3 Result;
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			real32 Sum = A[Row][0] * B[0][Column];
			for (uint32 Index = 1; Index < 3; ++Index) {
				Sum += A[Row][Index] * B[Index][Column];
			}
			Result[Row][Column] = Sum;
		}
	}
	return Result;
}

inline vector3 Multiply(matrix3 const &A, vector3 const &B)                              // 0x16d50
{
	vector3 Result;
	for (uint32 Row = 0; Row < 3; ++Row) {
		real32 Sum = A[Row][0] * B[0];
		for (uint32 Index = 1; Index < 3; ++Index) {
			Sum += A[Row][Index] * B[Index];
		}
		Result[Row] = Sum;
	}
	return Result;
}

inline matrix3 Transpose(matrix3 const &A)                              // 0x16c20
{
	matrix3 Result;
	real32 const *From = A[0];
	real32 *To = Result[0];
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			To[3 * Column + Row] = From[3 * Row + Column];
		}
	}
	return Result;
}

inline real32 Determinant(matrix3 const &A)                              // 0x14b20
{
	return A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1]) - A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0]) + A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
}

// A matrix without an inverse is returned as it is. The two variables for the factor are needed: with one the operands of ten products change places
// wherever the function is expanded (0x26fc0, 0x2c0c0, 0x2a580).
inline matrix3 Inverse(matrix3 const &A)                              // 0x13c70
{
	matrix3 Result;
	real32 D = Determinant(A);
	if (D != 0.0f) {
		real32 Inverted = 1.0f / D;
		real32 Scale = Inverted;
		Result[0][0] = (A[1][1] * A[2][2] - A[1][2] * A[2][1]) * Scale;
		Result[1][0] = -((A[2][2] * A[1][0] - A[2][0] * A[1][2]) * Scale);
		Result[2][0] = (A[2][1] * A[1][0] - A[1][1] * A[2][0]) * Scale;
		Result[0][1] = -((A[0][1] * A[2][2] - A[0][2] * A[2][1]) * Scale);
		Result[1][1] = (A[0][0] * A[2][2] - A[2][0] * A[0][2]) * Scale;
		Result[2][1] = -((A[0][0] * A[2][1] - A[2][0] * A[0][1]) * Scale);
		Result[0][2] = (A[0][1] * A[1][2] - A[1][1] * A[0][2]) * Scale;
		Result[1][2] = -((A[0][0] * A[1][2] - A[1][0] * A[0][2]) * Scale);
		Result[2][2] = (A[1][1] * A[0][0] - A[1][0] * A[0][1]) * Scale;
	} else {
		Result = A;
	}
	return Result;
}

// First B, then A. (0x1e570)
inline quaternion Multiply(quaternion const &A, quaternion const &B)
{
	real32 const &AX = A[0];
	real32 const &AY = A[1];
	real32 const &AZ = A[2];
	vector3 AV(AX, AY, AZ);
	real32 AW = A[3];
	real32 const &BX = B[0];
	real32 const &BY = B[1];
	real32 const &BZ = B[2];
	vector3 BV(BX, BY, BZ);
	real32 BW = B[3];
	vector3 V = Cross(AV, BV) + AW * BV + BW * AV;
	real32 const &X = V[0];
	real32 const &Y = V[1];
	real32 const &Z = V[2];
	real32 W = AW * BW - Dot(AV, BV);
	return quaternion(X, Y, Z, W);
}

// The parentheses around the three squares are needed: without them the compiler orders the copy of the result differently.
inline matrix3 ToMatrix(quaternion const &Q)                              // 0x16b40
{
	matrix3 Result;
	real32 XX = (Q[0] * Q[0]);
	real32 YY = (Q[1] * Q[1]);
	real32 ZZ = (Q[2] * Q[2]);
	real32 XY = Q[0] * Q[1];
	real32 XZ = Q[0] * Q[2];
	real32 YZ = Q[1] * Q[2];
	real32 WX = Q[3] * Q[0];
	real32 WY = Q[3] * Q[1];
	real32 WZ = Q[3] * Q[2];
	Result[0][0] = 1.0f - 2.0f * (YY + ZZ);
	Result[0][1] = 2.0f * (XY - WZ);
	Result[0][2] = 2.0f * (XZ + WY);
	Result[1][0] = 2.0f * (XY + WZ);
	Result[1][1] = 1.0f - 2.0f * (XX + ZZ);
	Result[1][2] = 2.0f * (YZ - WX);
	Result[2][0] = 2.0f * (XZ - WY);
	Result[2][1] = 2.0f * (YZ + WX);
	Result[2][2] = 1.0f - 2.0f * (XX + YY);
	return Result;
}

inline vector3 &vector3::operator*=(real32 const &Scale)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		(*this)[Index] *= Scale;
	}
	return *this;
}

inline quaternion &quaternion::operator*=(real32 const &Scale)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] *= Scale;
	}
	return *this;
}

// The same with the result in place, one row at a time.
inline void Multiply(matrix3 const &A, matrix3 const &B, matrix3 &Result)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[Row][0] = A[Row][0] * B[0][0] + A[Row][1] * B[1][0] + A[Row][2] * B[2][0];
		Result[Row][1] = A[Row][0] * B[0][1] + A[Row][1] * B[1][1] + A[Row][2] * B[2][1];
		Result[Row][2] = A[Row][0] * B[0][2] + A[Row][1] * B[1][2] + A[Row][2] * B[2][2];
	}
}

inline void Multiply(matrix3 const &A, vector3 const &B, vector3 &Result)
{
	real32 X = B[0];
	real32 Y = B[1];
	real32 Z = B[2];
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[Row] = A[Row][0] * X + A[Row][1] * Y + A[Row][2] * Z;
	}
}

// The same on plain numbers.
inline void Multiply(real32 const *A, real32 const *B, real32 *Result)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[0] = A[0] * B[0] + A[1] * B[3] + A[2] * B[6];
		Result[1] = A[0] * B[1] + A[1] * B[4] + A[2] * B[7];
		Result[2] = A[0] * B[2] + A[1] * B[5] + A[2] * B[8];
		A += 3;
		Result += 3;
	}
}

inline void MultiplyInPlace(real32 const *A, real32 *B)
{
	real32 X = B[0];
	real32 Y = B[1];
	real32 Z = B[2];
	for (uint32 Row = 0; Row < 3; ++Row) {
		*B++ = A[0] * X + A[1] * Y + A[2] * Z;
		A += 3;
	}
}

// Brings the length close to one. Good for lengths that are nearly one already.
inline real32 InverseLengthFast(real32 X, real32 Y, real32 Z, real32 W)
{
	return (3.0f - (((X * X + Y * Y) + Z * Z) + W * W)) * 0.5f;
}

inline void NormalizeFast(quaternion &Q)
{
	real32 Scale = InverseLengthFast(Q[0], Q[1], Q[2], Q[3]);
	Q[0] *= Scale;
	Q[1] *= Scale;
	Q[2] *= Scale;
	Q[3] *= Scale;
}

void Normalize(vector3 *Vector, uint32 Count);

#endif
