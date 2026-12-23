// granny.dll 0x1e770-0x1f010, one function so far (0x1ee70: near/0x1ee70.cpp). File and function names are ours.
#include "granny/vector_types.h"

real32 Dot4(real32 const *A, real32 const *B)
{
	real32 Result = A[0] * B[0];
	for (int Index = 1; Index < 4; ++Index)
		Result += A[Index] * B[Index];
	return Result;
}
