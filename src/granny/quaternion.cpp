// granny.dll 0x1e770-0x1f010: a position, a rotation and a scale/shear given as plain arrays, moved by two matrices. File and function names are ours.
// Not matched: near/0x1e980.cpp, near/0x1ea80.cpp, near/0x1ecd0.cpp, near/0x1ee70.cpp. The unit's initialisers need its first function, 0x1e980.
#include "granny/vector_types.h"

void TransformPosition(vector3 const *Offset, vector3 const *Matrix, vector3 *Position);      // 0x1e980
void TransformRotation(vector3 const *Left, vector3 const *Right, quaternion *Rotation);      // 0x1ea80
void TransformScale(vector3 const *Left, vector3 const *Right, vector3 *Scale);               // 0x1ecd0

void TransformParts(vector3 const *Offset, vector3 const *Left, vector3 const *Right, vector3 *Position, quaternion *Rotation, vector3 *Scale)
{
	TransformPosition(Offset, Left, Position);
	TransformRotation(Left, Right, Rotation);
	TransformScale(Left, Right, Scale);
}

real32 Dot4(real32 const *A, real32 const *B)
{
	real32 Result = A[0] * B[0];
	for (int Index = 1; Index < 4; ++Index)
		Result += A[Index] * B[Index];
	return Result;
}
