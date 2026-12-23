// TransformRotation: 585 against 584 bytes: the same copy of the two matrix arguments as 0x1e980.
#include <math.h>
#include "granny/vector_types.h"
#include "granny/array.h"
// In vector_types.h for this draft: matrix3(vector3 const *Rows) copying row by row, quaternion::operator*=(real32) as a loop, Multiply(matrix3, matrix3) inline.
real32 Dot4(real32 const *A, real32 const *B);
quaternion ToQuaternion(matrix3 const &M);
void TransformRotation(vector3 const *Left, vector3 const *Right, quaternion *Rotation)
{
	matrix3 A(Left);
	matrix3 B(Right);
	quaternion Value = *Rotation;
	real32 Length = (real32)sqrt(Dot4(Value.E, Value.E));
	Value *= 1.0f / Length;
	matrix3 M = ToMatrix(Value);
	matrix3 Product = Multiply(Multiply(A, M), B);
	Value = ToQuaternion(Product);
	Value *= Length;
	MemoryCopy(Rotation, &Value, sizeof(Value));
}
