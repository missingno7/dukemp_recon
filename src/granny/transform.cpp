// granny.dll 0x27290-0x28060. File and function names are ours.
#include <math.h>
#include "granny/transform.h"
#include "granny/array.h"
#include "granny/change_basis.h"

inline quaternion operator+(quaternion const &A, quaternion const &B)                        // 0x27fc0
{
	quaternion Result;
	for (uint32 Index = 0; Index < 4; ++Index) {
		Result[Index] = A[Index] + B[Index];
	}
	return Result;
}

inline quaternion operator*(quaternion const &A, real32 const &Scale)                        // 0x28010
{
	quaternion Result;
	for (uint32 Index = 0; Index < 4; ++Index) {
		Result[Index] = A[Index] * Scale;
	}
	return Result;
}

void MultiplyMatrices(real32 const *A, real32 const *B, real32 *Result);
void MultiplyTransposed(real32 const *A, real32 const *B, real32 *Result);
void MultiplyVector(real32 const *A, real32 *B);

matrix_transform::matrix_transform() : Rotation(0.0f, 0.0f, 0.0f, 1.0f), Position(Zero), Matrix(Identity) {}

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

