// granny.dll 0x1e770-0x1f010: a position, a rotation and a scale/shear given as plain arrays, moved by two matrices. File and function names are ours.
// Not matched: near/0x1e980.cpp, near/0x1ea80.cpp, near/0x1ecd0.cpp. The unit's initialisers need its first function, 0x1e980.
#include <math.h>
#include "granny/vector_types.h"
quaternion ToQuaternion(matrix3 const &M);                                                    // 0x1ee70

void TransformPosition(vector3 const *Offset, vector3 const *Matrix, vector3 *Position);      // 0x1e980
void TransformRotation(vector3 const *Left, vector3 const *Right, quaternion *Rotation);      // 0x1ea80
void TransformScale(vector3 const *Left, vector3 const *Right, vector3 *Scale);               // 0x1ecd0

void TransformParts(vector3 const *Offset, vector3 const *Left, vector3 const *Right, vector3 *Position, quaternion *Rotation, vector3 *Scale)
{
	TransformPosition(Offset, Left, Position);
	TransformRotation(Left, Right, Rotation);
	TransformScale(Left, Right, Scale);
}

// 0x1ee70: 2 of 368 bytes differ: the original adds M[I][J] first in Result[J], every spelling tried adds M[J][I] first.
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
