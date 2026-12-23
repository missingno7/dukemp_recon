// granny.dll 0x26cb0-0x27290. File and function names are ours.
#include "granny/skeleton.h"
#include "granny/change_basis.h"

void bone::Start(skeleton &Skeleton)
{
	Parent = Skeleton.GetBone(ParentIndex);
	if (Parent == this) {
		Parent = 0;
	}
	Current = Rest;
	UpdateMatrix();
	RestMatrix = CurrentMatrix;
}

void bone::UpdateMatrix()
{
	Convert(CurrentMatrix, Current);
	if (Parent) {
		CurrentMatrix.Multiply(Parent->CurrentMatrix);
	}
}

transform bone::GetTransformFrom(bone const *Ancestor) const
{
	transform Result = Current;
	for (bone const *Bone = Parent; Bone && Bone != Ancestor; Bone = Bone->Parent) {
		Result.Multiply(Bone->Current);
	}
	return Result;
}

// Near (22 of 291 bytes): only the order of the operands of the products in the expanded Inverse(matrix3), as in rst_controller::ChangeBasis.
void bone::ChangeBasis(vector3 const &Move, matrix3 const &Matrix)
{
	matrix3 InverseMatrix = Inverse(Matrix);
	::ChangeBasis(Move.E, Matrix[0], InverseMatrix[0], Rest.Position.E, Rest.Rotation.E, Rest.Scale[0]);
}

bone::bone() : field_c(0), field_10(Zero), FirstChild(0), NextSibling(0), ParentIndex(0)
{
	Parent = 0;
	Convert(CurrentMatrix, Current);
	RestMatrix = CurrentMatrix;
}

bone::~bone() {}
