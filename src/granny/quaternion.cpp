// granny.dll 0x1e770-0x1f010: a position, a rotation and a scale/shear given as plain arrays, moved by two matrices. File and function names are ours.
#include <math.h>
#include "granny/vector_types.h"
#include "granny/array.h"
#include "granny/change_basis.h"
quaternion ToQuaternion(matrix3 const &M);                                                    // 0x1ee70

void ChangePositionBasis(real32 const *Move, real32 const *Matrix, real32 *Position)
{
	vector3 Offset(Move);
	matrix3 M(Matrix);
	vector3 Value(Position);
	Value = Multiply(M, Value) + Offset;
	MemoryCopy(Position, &Value, sizeof(Value));
}

// Makes the length one and gives the old length.
inline void Normalize(quaternion &Q, real32 &Length)
{
	Length = (real32)sqrt(Dot4(Q.E, Q.E));
	Q *= 1.0f / Length;
}

void ChangeRotationBasis(real32 const *Matrix, real32 const *InverseMatrix, real32 *Rotation)
{
	matrix3 M(Matrix);
	matrix3 InverseM(InverseMatrix);
	quaternion Value(Rotation);
	real32 Length;
	Normalize(Value, Length);
	matrix3 Turn = ToMatrix(Value);
	Turn = Multiply(Multiply(M, Turn), InverseM);
	Value = ToQuaternion(Turn);
	Value *= Length;
	MemoryCopy(Rotation, &Value, sizeof(Value));
}

void ChangeScaleBasis(real32 const *Matrix, real32 const *InverseMatrix, real32 *Scale)
{
	matrix3 M(Matrix);
	matrix3 InverseM(InverseMatrix);
	matrix3 Value(Scale);
	Value = Multiply(Multiply(M, Value), InverseM);
	MemoryCopy(Scale, &Value, sizeof(Value));
}

void ChangeBasis(real32 const *Move, real32 const *Matrix, real32 const *InverseMatrix, real32 *Position, real32 *Rotation, real32 *Scale)
{
	ChangePositionBasis(Move, Matrix, Position);
	ChangeRotationBasis(Matrix, InverseMatrix, Rotation);
	ChangeScaleBasis(Matrix, InverseMatrix, Scale);
}

// 0x1ee70: 2 of 368 bytes differ: the original loads M[I][J] first in Result[J], every spelling tried (about 850, also access through E, flat indices, a sum in
// a variable or a function, number of symbols in front) loads M[J][I] first or changes more.
quaternion ToQuaternion(matrix3 const &M)
{
	quaternion Result;
	for (uint32 Component = 0; Component < 4; ++Component) {
		Result[Component] = 0.0f;
	}
	real32 Trace = 0.0f;
	for (uint32 Index = 0; Index < 3; ++Index) {
		Trace += M[Index][Index];
	}
	if (Trace > 0.0f) {
		real32 Root = (real32)sqrt(Trace + 1.0f);
		Result[3] = Root * 0.5f;
		real32 Scale = 0.5f / Root;
		Result[0] = (M[2][1] - M[1][2]) * Scale;
		Result[1] = (M[0][2] - M[2][0]) * Scale;
		Result[2] = (M[1][0] - M[0][1]) * Scale;
	} else {
		uint32 I = 0;
		if (M[1][1] > M[0][0]) {
			I = 1;
		}
		if (M[2][2] > M[I][I]) {
			I = 2;
		}
		uint32 J = (I + 1) % 3;
		uint32 K = (I + 2) % 3;
		real32 Root = (real32)sqrt(M[I][I] - (M[J][J] + M[K][K]) + 1.0f);
		Result[I] = Root * 0.5f;
		real32 Scale = 0.5f / Root;
		Result[J] = (M[I][J] + M[J][I]) * Scale;
		Result[K] = (M[K][I] + M[I][K]) * Scale;
		Result[3] = (M[K][J] - M[J][K]) * Scale;
	}
	return Result;
}

real32 Dot4(real32 const *A, real32 const *B)
{
	real32 Result = A[0] * B[0];
	for (int Index = 1; Index < 4; ++Index)
		Result += A[Index] * B[Index];
	return Result;
}
