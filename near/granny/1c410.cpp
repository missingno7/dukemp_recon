// granny 0x1c410, bspline_motion.cpp: 668 bytes, 5 differ; 22 attempts and two automatic searches: only [esi+ecx-8] against [ecx+esi-8] in the address of Rotations[Index]
void bspline_motion::ChangeBasis(real32 const *Move, real32 const *Matrix)
{
	uint32 Index;
	matrix3 InverseMatrix = Inverse(matrix3(Matrix));
	for (Index = 0; Index < Positions.GetCount(); Index += 3) {
		ChangePositionBasis(Move, Matrix, &Positions[Index]);
	}
	quaternion Last(0.0f, 0.0f, 0.0f, 0.0f);
	for (Index = 0; Index < Rotations.GetCount(); Index += 4) {
		ChangeRotationBasis(Matrix, InverseMatrix[0], &Rotations[Index]);
		if (((Last[0] * Rotations[Index] + Last[3] * Rotations[Index + 3]) + Last[2] * Rotations[Index + 2]) + Last[1] * Rotations[Index + 1] < 0.0f) {
			Rotations[Index] = -Rotations[Index];
			Rotations[Index + 1] = -Rotations[Index + 1];
			Rotations[Index + 2] = -Rotations[Index + 2];
			Rotations[Index + 3] = -Rotations[Index + 3];
		}
		Last[0] = Rotations[Index];
		Last[1] = Rotations[Index + 1];
		Last[2] = Rotations[Index + 2];
		Last[3] = Rotations[Index + 3];
	}
	for (Index = 0; Index < Scales.GetCount(); Index += 9) {
		ChangeScaleBasis(Matrix, InverseMatrix[0], &Scales[Index]);
	}
}
