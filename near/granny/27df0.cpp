// granny 0x27df0, transform.cpp: 456 bytes, 28 differ, agree 0.950; 17 attempts and an automatic search: order of the two factors in three products of the inlined ToMatrix(), and one addition placed later
inline matrix3 Product(matrix3 const &A, matrix3 const &B)
{
	matrix3 Result;
	for (uint32 Row = 0; Row < 3; ++Row) {
		for (uint32 Column = 0; Column < 3; ++Column) {
			real32 Sum = A[Row][0] * B[0][Column];
			for (uint32 Index = 1; Index < 3; ++Index) {
				Sum += A[Row][Index] * B[Index][Column];
			}
			Result[Row][Column] = Sum;
		}
	}
	return Result;
}

void Convert(matrix_transform &To, transform const &From)
{
	To.Rotation = From.Rotation;
	NormalizeFast(To.Rotation);
	matrix3 Result = Product(ToMatrix(To.Rotation), From.Scale);
	To.Matrix = Result;
	To.Position = From.Position;
}
