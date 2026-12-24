// granny.dll 0x27290-0x28060. File and function names are ours.
#include <math.h>
#include "granny/transform.h"
#include "granny/array.h"
#include "granny/change_basis.h"

template <class T> inline tquaternion<T> operator+(tquaternion<T> const &A, tquaternion<T> const &B)                        // 0x27fc0
{
	tquaternion<T> Result;
	for (uint32 Index = 0; Index < 4; ++Index) {
		Result[Index] = A[Index] + B[Index];
	}
	return Result;
}

template <class T> inline tquaternion<T> operator*(tquaternion<T> const &A, T const &Scale)                        // 0x28010
{
	tquaternion<T> Result;
	for (uint32 Index = 0; Index < 4; ++Index) {
		Result[Index] = A[Index] * Scale;
	}
	return Result;
}

void MultiplyMatrices(real32 const *A, real32 const *B, real32 *Result);
void MultiplyTransposed(real32 const *A, real32 const *B, real32 *Result);
void MultiplyVector(real32 const *A, real32 *B);

matrix_transform::matrix_transform() : Rotation(0.0f, 0.0f, 0.0f, 1.0f), Position(Zero), Matrix(Identity) {}

// First B, then A.
inline void Multiply(quaternion const &A, quaternion const &B, quaternion &Result)
{
	real32 X = B[0];
	real32 Y = B[1];
	real32 Z = B[2];
	real32 W = B[3];
	Result[0] = (Z * A[1] - Y * A[2]) + W * A[0] + X * A[3];
	Result[1] = (X * A[2] - Z * A[0]) + W * A[1] + Y * A[3];
	Result[2] = (Y * A[0] - X * A[1]) + W * A[2] + Z * A[3];
	Result[3] = W * A[3] - (X * A[0] + Y * A[1] + Z * A[2]);
}

void matrix_transform::Multiply(matrix_transform const &Other)
{
	::Multiply(Other.Rotation, Rotation, Rotation);
	MultiplyInPlace(Other.Matrix[0], &Position[0]);
	Position[0] = Position[0] + Other.Position[0];
	Position[1] = Position[1] + Other.Position[1];
	Position[2] = Position[2] + Other.Position[2];
	matrix3 Result;
	::Multiply(Other.Matrix[0], Matrix[0], Result[0]);
	MemoryCopy(&Matrix, &Result, sizeof(Matrix));
}

template <class T> inline tquaternion<T> operator*(T const &Scale, tquaternion<T> const &A)
{
	return A * Scale;
}

inline quaternion Blend(quaternion const &A, quaternion const &B, real32 Weight)
{
	real32 WeightA = 1.0f - Weight;
	real32 WeightB = Weight;
	real32 Cosine = Dot4(&A[0], &B[0]);
	real32 Sign = 1.0f;
	if (Cosine < 0.0f) {
		Sign = -1.0f;
		Cosine = -Cosine;
	}
	if (1.0f - Cosine > 0.0001f) {
		real32 Angle = (real32)acos(Cosine);
		real32 Scale = 1.0f / (real32)sin(Angle);
		WeightA = (real32)sin(Angle * WeightA) * Scale * Sign;
		WeightB = (real32)sin(Angle * WeightB) * Scale;
	} else {
		WeightA = Sign * WeightA;
	}
	return WeightA * A + WeightB * B;
}

inline void Mix(real32 const &Rest, real32 &A, real32 const &Weight, real32 const &B)
{
	real32 Sum = Rest * A + Weight * B;
	A = Sum;
}

// The bytes show that some elements of Scale are reached through a reference and others directly: 168 of the 512 ways to split the nine are exact, the same form for all
// nine never is. Which split the author had is open; ours is the first row through Mix.
void transform::Blend(real32 Weight, transform const &Other)
{
	real32 Rest = 1.0f - Weight;
	Position = Rest * Position + Weight * Other.Position;
	Rotation = ::Blend(Rotation, Other.Rotation, Weight);
	Mix(Rest, Scale[0][0], Weight, Other.Scale[0][0]);
	Mix(Rest, Scale[0][1], Weight, Other.Scale[0][1]);
	Mix(Rest, Scale[0][2], Weight, Other.Scale[0][2]);
	Scale[1][0] = Rest * Scale[1][0] + Weight * Other.Scale[1][0];
	Scale[1][1] = Rest * Scale[1][1] + Weight * Other.Scale[1][1];
	Scale[1][2] = Rest * Scale[1][2] + Weight * Other.Scale[1][2];
	Scale[2][0] = Rest * Scale[2][0] + Weight * Other.Scale[2][0];
	Scale[2][1] = Rest * Scale[2][1] + Weight * Other.Scale[2][1];
	Scale[2][2] = Rest * Scale[2][2] + Weight * Other.Scale[2][2];
	NormalizeFast(Rotation);
}

inline real32 SquareLength(real32 X, real32 Y, real32 Z, real32 W)
{
	return X * X + Y * Y + Z * Z + W * W;
}

inline real32 ScaleOf(real32 const &Length)
{
	return (3.0f - Length) * 0.5f;
}

// The same with the length brought close to one. The three references are counted by the compiler and decide the order of the terms in MultiplyRows (as in 0x1e570).
inline void MultiplyNormalized(real32 const *A, real32 const *B, real32 *Result)
{
	real32 BX = B[0];
	real32 BY = B[1];
	real32 BZ = B[2];
	real32 BW = B[3];
	real32 const &AX = A[0];
	real32 const &AY = A[1];
	real32 const &AZ = A[2];
	real32 X = ((BZ * AY - BY * AZ) + BW * AX + BX * A[3]);
	real32 Y = ((BX * AZ - BZ * AX) + BW * AY + BY * A[3]);
	real32 Z = ((BY * AX - BX * AY) + BW * AZ + BZ * A[3]);
	real32 W = (BW * A[3] - ((BX * AX) + (BY * AY) + (BZ * AZ)));
	real64 Scale = ScaleOf(SquareLength(X, Y, Z, W));
	Result[0] = (real32)(X * Scale);
	Result[1] = (real32)(Y * Scale);
	Result[2] = (real32)(Z * Scale);
	Result[3] = (real32)(W * Scale);
}

// Rows of A times B.
inline void MultiplyRows(real32 const *A, real32 const *B, vector3 *Result)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		(*Result)[0] = (A[0] * B[0] + A[1] * B[3] + A[2] * B[6]);
		(*Result)[1] = (A[0] * B[1] + A[1] * B[4] + A[2] * B[7]);
		(*Result)[2] = (A[0] * B[2] + A[1] * B[5] + A[2] * B[8]);
		A += 3;
		++Result;
	}
}

// 0x27b90, 0x27c00 and 0x27c70 stay equal as inline functions and are then called here as in the original.
void transform::Multiply(transform const &Other)
{
	MultiplyNormalized(&Other.Rotation[0], &Rotation[0], &Rotation[0]);
	quaternion const &OtherRotation = Other.Rotation;
	matrix3 OtherMatrix = ToMatrix(OtherRotation);
	matrix3 Matrix = ToMatrix(Rotation);
	matrix3 Result;
	MultiplyRows(Matrix[0], Scale[0], (vector3 *)&Result);
	MultiplyMatrices(Other.Scale[0], Result[0], Scale[0]);
	MultiplyTransposed(Matrix[0], Scale[0], Result[0]);
	MemoryCopy(&Scale, &Result, sizeof(Scale));
	MultiplyVector(Other.Scale[0], &Position[0]);
	MultiplyVector(OtherMatrix[0], &Position[0]);
	Position[0] = Position[0] + Other.Position[0];
	Position[1] = Position[1] + Other.Position[1];
	Position[2] = Position[2] + Other.Position[2];
}

void MultiplyMatrices(real32 const *A, real32 const *B, real32 *Result)                 // 0x27b90
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[0] = (A[0] * B[0] + A[1] * B[3] + A[2] * B[6]);
		real32 Left = A[0];
		Result[1] = Left * B[1] + A[1] * B[4] + A[2] * B[7];
		Result[2] = A[0] * B[2] + A[1] * B[5] + A[2] * B[8];
		A += 3;
		Result += 3;
	}
}

void MultiplyTransposed(real32 const *A, real32 const *B, real32 *Result)       // 0x27c00, A transposed
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		Result[0] = (A[0] * B[0] + A[3] * B[3] + A[6] * B[6]);
		real32 Left = A[0];
		Result[1] = Left * B[1] + A[3] * B[4] + A[6] * B[7];
		Result[2] = A[0] * B[2] + A[3] * B[5] + A[6] * B[8];
		++A;
		Result += 3;
	}
}

void MultiplyVector(real32 const *A, real32 *B)                                // 0x27c70
{
	real32 X = B[0];
	real32 Y = B[1];
	real32 Z = B[2];
	for (uint32 Row = 0; Row < 3; ++Row) {
		*B++ = A[0] * X + A[1] * Y + A[2] * Z;
		A += 3;
	}
}

void transform::Clear(uint32 Keep)
{
	vector3 NewPosition = Position;
	quaternion NewRotation = Rotation;
	matrix3 NewScale = Scale;
	for (uint32 Axis = 0; Axis < 3; ++Axis) {
		if (!(Keep & (1 << Axis))) {
			NewPosition[Axis] = 0.0f;
		}
		if (!(Keep & (8 << Axis))) {
			NewRotation[Axis] = 0.0f;
		}
		if (!(Keep & (0x40 << Axis))) {
			vector3 Unit(Zero);
			Unit[Axis] = 1.0f;
			for (uint32 Row = 0; Row < 3; ++Row) {
				NewScale[Row][Axis] = Unit[Row];
			}
		}
	}
	Position = NewPosition;
	Rotation = NewRotation * (1.0f / (real32)sqrt(Dot4(&NewRotation[0], &NewRotation[0])));
	Scale = NewScale;
}

void Convert(matrix_transform &To, transform const &From)
{
	To.Rotation = From.Rotation;
	NormalizeFast(To.Rotation);
	matrix3 Result = Multiply(ToMatrix(To.Rotation), From.Scale);
	To.Matrix = Result;
	To.Position = From.Position;
}
