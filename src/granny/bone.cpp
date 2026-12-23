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

bone::bone() : field_c(0), field_10(Zero), FirstChild(0), NextSibling(0), ParentIndex(0)
{
	Parent = 0;
	Convert(CurrentMatrix, Current);
	RestMatrix = CurrentMatrix;
}

bone::~bone() {}
