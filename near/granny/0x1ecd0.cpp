// TransformScale: 272 against 343 bytes: the same copy of three matrix arguments as 0x1e980.
#include <math.h>
#include "granny/vector_types.h"
#include "granny/array.h"
// In vector_types.h for this draft: matrix3(vector3 const *Rows) copying row by row, quaternion::operator*=(real32) as a loop, Multiply(matrix3, matrix3) inline.
real32 Dot4(real32 const *A, real32 const *B);
quaternion ToQuaternion(matrix3 const &M);
void TransformScale(vector3 const *Left, vector3 const *Right, vector3 *Scale)
{
	matrix3 A(Left);
	matrix3 B(Right);
	matrix3 Value(Scale);
	A = Multiply(A, Value);
	Value = Multiply(A, B);
	MemoryCopy(Scale, &Value, sizeof(Value));
}

