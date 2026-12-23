// Vectors and matrices of the library: plain arrays, rows of three in a matrix. Class names are ours; the original ones are unknown.
// Templates over the number type: the original has the bodies of these functions behind the last function of each unit, where the compiler
// puts only instances of templates; an ordinary inline function would follow its first user.
#ifndef GRANNY_VECTOR_TYPES_H
#define GRANNY_VECTOR_TYPES_H
#include "granny/geometry_constants.h"

template <class T> struct tvector3 {
	T E[3];

	tvector3() {}
	tvector3(T const *Source);
	tvector3(zero_tag const &);                              // 0x13ac0
	tvector3(T const &X, T const &Y, T const &Z);            // 0x1fa70
	tvector3 &operator*=(T const &Scale);                    // 0x1fb10
	T &operator[](int Index) { return E[Index]; }
	T const &operator[](int Index) const { return E[Index]; }
};

template <class T> struct tvector4 {
	T E[4];

	tvector4() {}
	tvector4(T const *Source);
	tvector4(T const &X, T const &Y, T const &Z, T const &W);
	T &operator[](int Index) { return E[Index]; }
	T const &operator[](int Index) const { return E[Index]; }
};

template <class T> struct tquaternion {
	T E[4];

	tquaternion() {}
	tquaternion(zero_tag const &);                           // 0x3b8f0
	tquaternion(T const *Source);
	tquaternion(T const &X, T const &Y, T const &Z, T const &W); // 0x13a90
	tquaternion &operator*=(T const &Scale);
	T &operator[](int Index) { return E[Index]; }
	T const &operator[](int Index) const { return E[Index]; }
};

template <class T> struct tmatrix3 {
	T E[3][3];

	tmatrix3() {}
	tmatrix3(identity_tag const &);                          // 0x164e0
	tmatrix3(T const *Source);
	tmatrix3(tvector3<T> const *Rows)
	{
		for (uint32 Row = 0; Row < 3; ++Row) {
			(tvector3<T> &)E[Row] = Rows[Row];
		}
	}
	T *operator[](int Row) { return E[Row]; }
	T const *operator[](int Row) const { return E[Row]; }
};

typedef tvector3<real32> vector3;
typedef tvector4<real32> vector4;
typedef tquaternion<real32> quaternion;
typedef tmatrix3<real32> matrix3;

template <class T> inline tvector3<T>::tvector3(T const *Source)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		(*this)[Index] = Source[Index];
	}
}

template <class T> inline tvector3<T>::tvector3(zero_tag const &)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		(*this)[Index] = 0.0f;
	}
}

template <class T> inline tvector3<T>::tvector3(T const &X, T const &Y, T const &Z)
{
	(*this)[0] = X;
	(*this)[1] = Y;
	(*this)[2] = Z;
}

template <class T> inline tvector4<T>::tvector4(T const *Source)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] = Source[Index];
	}
}

template <class T> inline tvector4<T>::tvector4(T const &X, T const &Y, T const &Z, T const &W)
{
	(*this)[0] = X;
	(*this)[1] = Y;
	(*this)[2] = Z;
	(*this)[3] = W;
}

template <class T> inline tquaternion<T>::tquaternion(zero_tag const &)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] = 0.0f;
	}
}

template <class T> inline tquaternion<T>::tquaternion(T const *Source)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] = Source[Index];
	}
}

template <class T> inline tquaternion<T>::tquaternion(T const &X, T const &Y, T const &Z, T const &W)
{
	(*this)[0] = X;
	(*this)[1] = Y;
	(*this)[2] = Z;
	(*this)[3] = W;
}

template <class T> inline tmatrix3<T>::tmatrix3(identity_tag const &)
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

template <class T> inline tmatrix3<T>::tmatrix3(T const *Source)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			(*this)[Row][Column] = *Source++;
		}
	}
}

template <class T> inline tvector3<T> operator-(tvector3<T> const &A, tvector3<T> const &B)
{
	tvector3<T> Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = A[Index] - B[Index];
	}
	return Result;
}

template <class T> inline T Dot(tvector3<T> const &A, tvector3<T> const &B)
{
	T Result = A[0] * B[0];
	for (uint32 Index = 1; Index < 3; ++Index) {
		Result += A[Index] * B[Index];
	}
	return Result;
}

template <class T> inline tvector3<T> Cross(tvector3<T> const &A, tvector3<T> const &B)
{
	return tvector3<T>(A[1] * B[2] - A[2] * B[1], A[2] * B[0] - A[0] * B[2], A[0] * B[1] - A[1] * B[0]);
}

template <class T> inline tvector3<T> operator-(tvector3<T> const &A)                              // 0x16d00
{
	tvector3<T> Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = -A[Index];
	}
	return Result;
}

template <class T> inline tvector3<T> operator+(tvector3<T> const &A, tvector3<T> const &B)                              // 0x1e6d0
{
	tvector3<T> Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = A[Index] + B[Index];
	}
	return Result;
}

template <class T> inline tvector3<T> operator*(tvector3<T> const &A, T const &Scale)                              // 0x1e720
{
	tvector3<T> Result;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Result[Index] = A[Index] * Scale;
	}
	return Result;
}

template <class T> inline tvector3<T> operator*(T const &Scale, tvector3<T> const &A)
{
	return A * Scale;
}

template <class T> inline tmatrix3<T> Multiply(tmatrix3<T> const &A, tmatrix3<T> const &B)                              // 0x16c70
{
	tmatrix3<T> Result;
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			T Sum = A[Row][0] * B[0][Column];
			for (uint32 Index = 1; Index < 3; ++Index) {
				Sum += A[Row][Index] * B[Index][Column];
			}
			Result[Row][Column] = Sum;
		}
	}
	return Result;
}

template <class T> inline tvector3<T> Multiply(tmatrix3<T> const &A, tvector3<T> const &B)                              // 0x16d50
{
	tvector3<T> Result;
	for (uint32 Row = 0; Row < 3; ++Row) {
		T Sum = A[Row][0] * B[0];
		for (uint32 Index = 1; Index < 3; ++Index) {
			Sum += A[Row][Index] * B[Index];
		}
		Result[Row] = Sum;
	}
	return Result;
}

template <class T> inline tmatrix3<T> Transpose(tmatrix3<T> const &A)                              // 0x16c20
{
	tmatrix3<T> Result;
	T const *From = A[0];
	T *To = Result[0];
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			To[3 * Column + Row] = From[3 * Row + Column];
		}
	}
	return Result;
}

template <class T> inline T Determinant(tmatrix3<T> const &A)                              // 0x14b20
{
	return A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1]) - A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0]) + A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
}

// A matrix without an inverse is returned as it is. The two variables for the factor are needed: with one the operands of ten products change places
// wherever the function is expanded (0x26fc0, 0x2c0c0, 0x2a580).
template <class T> inline tmatrix3<T> Inverse(tmatrix3<T> const &A)                              // 0x13c70
{
	tmatrix3<T> Result;
	T D = Determinant(A);
	if (D != 0.0f) {
		T Inverted = 1.0f / D;
		T Scale = Inverted;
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
template <class T> inline tquaternion<T> Multiply(tquaternion<T> const &A, tquaternion<T> const &B)
{
	T const &AX = A[0];
	T const &AY = A[1];
	T const &AZ = A[2];
	tvector3<T> AV(AX, AY, AZ);
	T AW = A[3];
	T const &BX = B[0];
	T const &BY = B[1];
	T const &BZ = B[2];
	tvector3<T> BV(BX, BY, BZ);
	T BW = B[3];
	tvector3<T> V = Cross(AV, BV) + AW * BV + BW * AV;
	T const &X = V[0];
	T const &Y = V[1];
	T const &Z = V[2];
	T W = AW * BW - Dot(AV, BV);
	return tquaternion<T>(X, Y, Z, W);
}

// The parentheses around the three squares are needed: without them the compiler orders the copy of the result differently.
template <class T> inline tmatrix3<T> ToMatrix(tquaternion<T> const &Q)                              // 0x16b40
{
	tmatrix3<T> Result;
	T XX = (Q[0] * Q[0]);
	T YY = (Q[1] * Q[1]);
	T ZZ = (Q[2] * Q[2]);
	T XY = Q[0] * Q[1];
	T XZ = Q[0] * Q[2];
	T YZ = Q[1] * Q[2];
	T WX = Q[3] * Q[0];
	T WY = Q[3] * Q[1];
	T WZ = Q[3] * Q[2];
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

template <class T> inline tvector3<T> &tvector3<T>::operator*=(T const &Scale)
{
	for (uint32 Index = 0; Index < 3; ++Index) {
		(*this)[Index] *= Scale;
	}
	return *this;
}

template <class T> inline tquaternion<T> &tquaternion<T>::operator*=(T const &Scale)
{
	for (uint32 Index = 0; Index < 4; ++Index) {
		(*this)[Index] *= Scale;
	}
	return *this;
}

// The same with the result in place, one row at a time.
template <class T> inline void Multiply(tmatrix3<T> const &A, tmatrix3<T> const &B, tmatrix3<T> &Result)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[Row][0] = A[Row][0] * B[0][0] + A[Row][1] * B[1][0] + A[Row][2] * B[2][0];
		Result[Row][1] = A[Row][0] * B[0][1] + A[Row][1] * B[1][1] + A[Row][2] * B[2][1];
		Result[Row][2] = A[Row][0] * B[0][2] + A[Row][1] * B[1][2] + A[Row][2] * B[2][2];
	}
}

template <class T> inline void Multiply(tmatrix3<T> const &A, tvector3<T> const &B, tvector3<T> &Result)
{
	T X = B[0];
	T Y = B[1];
	T Z = B[2];
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[Row] = A[Row][0] * X + A[Row][1] * Y + A[Row][2] * Z;
	}
}

// The same on plain numbers.
template <class T> inline void Multiply(T const *A, T const *B, T *Result)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[0] = (A[0] * B[0] + A[1] * B[3] + A[2] * B[6]);
		Result[1] = (A[0] * B[1] + A[1] * B[4] + A[2] * B[7]);
		Result[2] = (A[0] * B[2] + A[1] * B[5] + A[2] * B[8]);
		A += 3;
		Result += 3;
	}
}

template <class T> inline void MultiplyInPlace(T const *A, T *B)
{
	T X = B[0];
	T Y = B[1];
	T Z = B[2];
	for (uint32 Row = 0; Row < 3; ++Row) {
		*B++ = A[0] * X + A[1] * Y + A[2] * Z;
		A += 3;
	}
}

// Brings the length close to one. Good for lengths that are nearly one already.
template <class T> inline T InverseLengthFast(tquaternion<T> const &Q)
{
	T Length = (Q[0] * Q[0] + Q[1] * Q[1] + Q[2] * Q[2] + Q[3] * Q[3]);
	return (3.0f - Length) * 0.5f;
}

template <class T> inline void NormalizeFast(tquaternion<T> &Q)
{
	T Scale = InverseLengthFast(Q);
	Q[0] *= Scale;
	Q[1] *= Scale;
	Q[2] *= Scale;
	Q[3] *= Scale;
}

void Normalize(vector3 *Vector, uint32 Count);

#endif
