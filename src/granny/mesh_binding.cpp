// granny.dll 0x1cc80-0x1d020. File and function names are ours.
#include "granny/mesh_binding.h"

void mesh_binding::Build(mesh &Mesh, skeleton *NewSkeleton)
{
	Skeleton = NewSkeleton;
	BoneIndices.Allocate(Mesh.GetBoneCount(), false);
	mesh_bone const *Bone = Mesh.GetBones();
	for (uint32 Index = 0; Index < BoneIndices.GetCount(); ++Index, ++Bone) {
		BoneIndices[Index] = 0;
		Skeleton->FindBone(Bone->GetName().GetText(), BoneIndices[Index]);
	}
	Mesh.FindHeaviestBones(*this, BoneOfPoint);
}

uint32 mesh_binding::GetBoneOfPoint(uint32 Point) const { return BoneOfPoint[Point]; }

mesh_binding::mesh_binding() {}

mesh_binding::~mesh_binding() {}
