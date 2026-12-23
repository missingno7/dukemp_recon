// granny 0x278d0, transform.cpp: 701 bytes, 576 ours; 25 attempts and an automatic search: ours does not inline the first matrix product; a product with an index for the rows is inlined (688 bytes, agree 0.73) but then the loop differs
inline void MultiplyNormalized(real32 const *A, real32 const *B, real32 *Result)
{
	real32 BX = B[0];
	real32 BY = B[1];
	real32 BZ = B[2];
	real32 BW = B[3];
	real32 X = BZ * A[1] - BY * A[2] + BW * A[0] + BX * A[3];
	real32 Y = BX * A[2] - BZ * A[0] + BW * A[1] + BY * A[3];
	real32 Z = BY * A[0] - BX * A[1] + BW * A[2] + BZ * A[3];
	real32 W = BW * A[3] - (BX * A[0] + BY * A[1] + BZ * A[2]);
	real32 Scale = (3.0f - (((W * W + Z * Z) + Y * Y) + X * X)) * 0.5f;
	Result[0] = X * Scale;
	Result[1] = Y * Scale;
	Result[2] = Z * Scale;
	Result[3] = W * Scale;
}

void transform::Multiply(transform const &Other)
{
	MultiplyNormalized(&Other.Rotation[0], &Rotation[0], &Rotation[0]);
	matrix3 OtherMatrix = ToMatrix(Other.Rotation);
	matrix3 Matrix = ToMatrix(Rotation);
	matrix3 Result;
	::Multiply(Matrix[0], Scale[0], Result[0]);
	MultiplyMatrices(Other.Scale[0], Result[0], Scale[0]);
	MultiplyTransposed(Matrix[0], Scale[0], Result[0]);
	MemoryCopy(&Scale, &Result, sizeof(Scale));
	MultiplyVector(Other.Scale[0], &Position[0]);
	MultiplyVector(OtherMatrix[0], &Position[0]);
	Position[0] += Other.Position[0];
	Position[1] += Other.Position[1];
	Position[2] += Other.Position[2];
}
