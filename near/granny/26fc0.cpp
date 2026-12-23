// granny 0x26fc0, bone.cpp: 304 bytes, 22 differ; 60 attempts: only the order of the two factors in the products of the inlined Inverse(); a reference `transform &Of = Rest` in front turns all of them right, but then the member is addressed too early
void bone::ChangeBasis(real32 const *Move, real32 const *Matrix)
{
	matrix3 InverseMatrix = Inverse(*(matrix3 const *)Matrix);
	::ChangeBasis(Move, Matrix, InverseMatrix[0], &Rest.Position[0], &Rest.Rotation[0], Rest.Scale[0]);
}
