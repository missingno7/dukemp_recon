// granny.dll 0x15240-0x16de0, one function so far. File and function names are ours.
#include "granny/vector_types.h"

matrix3 Multiply(matrix3 const &A, matrix3 const &B)
{
	matrix3 Result;
	for (int Row = 0; Row < 3; ++Row)
		for (int Column = 0; Column < 3; ++Column) {
			real32 Sum = A[Row][0] * B[0][Column];
			for (int Index = 1; Index < 3; ++Index)
				Sum += A[Row][Index] * B[Index][Column];
			Result[Row][Column] = Sum;
		}
	return Result;
}
