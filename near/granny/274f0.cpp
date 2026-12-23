// granny 0x274f0, transform.cpp: 343 bytes, 22 differ; 60 attempts and an automatic search (best 12): order of the three products in the inlined matrix product
void matrix_transform::Multiply(matrix_transform const &Other)
{
	::Multiply(Other.Rotation, Rotation, Rotation);
	MultiplyInPlace(Other.Matrix[0], &Position[0]);
	Position[0] += Other.Position[0];
	Position[1] += Other.Position[1];
	Position[2] += Other.Position[2];
	matrix3 Result;
	::Multiply(Other.Matrix[0], Matrix[0], Result[0]);
	MemoryCopy(&Matrix, &Result, sizeof(Matrix));
}

// used by the functions of this unit in near/
// First B, then A.
inline void Multiply(quaternion const &A, quaternion const &B, quaternion &Result)
{
	real32 X = B[0];
	real32 Y = B[1];
	real32 Z = B[2];
	real32 W = B[3];
	Result[0] = Z * A[1] - Y * A[2] + W * A[0] + X * A[3];
	Result[1] = X * A[2] - Z * A[0] + W * A[1] + Y * A[3];
	Result[2] = Y * A[0] - X * A[1] + W * A[2] + Z * A[3];
	Result[3] = W * A[3] - (X * A[0] + Y * A[1] + Z * A[2]);
}


// used by the functions of this unit in near/
// The same with the length brought close to one.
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


// used by the functions of this unit in near/
inline quaternion Blend(quaternion const &A, quaternion const &B, real32 Weight)
{
	real32 WeightA = 1.0f - Weight;
	real32 WeightB = Weight;
	real32 Cosine = Dot4(&A[0], &B[0]);
	real32 Sign = 1.0f;
	if (Cosine < 0.0f) {
		Sign = -1.0f;
		Cosine = -Cosine;
	}
	if (1.0f - Cosine > 0.0001f) {
		real32 Angle = (real32)acos(Cosine);
		real32 Scale = 1.0f / (real32)sin(Angle);
		WeightA = (real32)sin(Angle * WeightA) * Scale * Sign;
		WeightB = (real32)sin(Angle * WeightB) * Scale;
	} else {
		WeightA = Sign * WeightA;
	}
	return A * WeightA + B * WeightB;
}

