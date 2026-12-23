// TransformPosition: 224 against 250 bytes: the original copies the 3x3 argument in a loop of three row copies, every spelling tried (8 rows types, ctors, loops) becomes rep movs or a 255 byte element loop.
#include <math.h>
#include "granny/vector_types.h"
#include "granny/array.h"
// In vector_types.h for this draft: matrix3(vector3 const *Rows) copying row by row, quaternion::operator*=(real32) as a loop, Multiply(matrix3, matrix3) inline.
real32 Dot4(real32 const *A, real32 const *B);
quaternion ToQuaternion(matrix3 const &M);
void TransformPosition(vector3 const *Offset, vector3 const *Matrix, vector3 *Position)
{
	vector3 Add = *Offset;
	matrix3 M(Matrix);
	vector3 Value = *Position;
	Value = Multiply(M, Value) + Add;
	MemoryCopy(Position, &Value, sizeof(Value));
}
