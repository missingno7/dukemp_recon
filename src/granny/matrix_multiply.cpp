// granny.dll 0x15240-0x16de0: the skeleton and the product of two matrices. File and function names are ours.
#include "granny/vector_types.h"
#include "granny/skeleton.h"

bone *skeleton::GetFirstBone()
{
	return Bones.Begin();
}

bone *skeleton::GetEndBone()
{
	return Bones.End();
}

bool skeleton::FindBone(char const *Name, uint32 &Index)
{
	bool Found = false;
	Index = 0;
	for (uint32 Each = 0; Each < GetBoneCount() && !Found; ++Each) {
		bone const *Bone = GetBone(Each);
		if (Bone->Name.Compare(Name) == 0) {
			Index = Each;
			Found = true;
		}
	}
	return Found;
}

bone *skeleton::GetBone(uint32 Index)
{
	return &Bones[Index];
}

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

bone *FindBone(skeleton &Skeleton, string const &Name)
{
	bone *Found = Skeleton.GetEndBone();
	for (bone *Each = Skeleton.GetFirstBone(); Each != Skeleton.GetEndBone() && Found == Skeleton.GetEndBone(); ++Each) {
		if (Each->Name.Compare(Name) == 0) {
			Found = Each;
		}
	}
	return Found;
}
