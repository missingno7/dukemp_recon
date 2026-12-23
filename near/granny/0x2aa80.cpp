// granny 0x2aa80 (stays in src/granny/mesh.cpp because AddWeighted 0x2a260 is only emitted with its caller): 859 bytes instead of 856, 1 compile.
#include "granny/mesh_binding.h"
#include "granny/text.h"

void mesh::Deform(mesh_binding const &Binding, array<mesh_point> &NewPoints, bool PointsWanted, array<mesh_point> &NewNormals, bool NormalsWanted, bool Normalized)
{
	skeleton *Skeleton = Binding.Skeleton;
	uint32 PointCount = Points.GetCount();
	if (PointCount < 1) {
		PointsWanted = false;
		NormalsWanted = false;
	}
	vector3 const *FromPoints = 0;
	vector3 *ToPoints = 0;
	vector3 const *FromNormals = 0;
	vector3 *ToNormals = 0;
	if (PointsWanted) {
		if (NewPoints.GetCount() < PointCount) {
			NewPoints.Allocate(PointCount, false);
		}
		MemorySet(NewPoints.Begin(), 0, PointCount * sizeof(vector3));
		FromPoints = Points.Begin();
		ToPoints = NewPoints.Begin();
	}
	if (NormalsWanted) {
		if (NewNormals.GetCount() < PointCount) {
			NewNormals.Allocate(PointCount, false);
		}
		MemorySet(NewNormals.Begin(), 0, PointCount * sizeof(vector3));
		FromNormals = Normals.Begin();
		ToNormals = NewNormals.Begin();
	}
	uint32 const *BoneIndex = Binding.BoneIndices.Begin();
	vector3 Nowhere(0.0f, 0.0f, 0.0f);
	for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone, ++BoneIndex) {
		matrix_transform const &Current = Skeleton->GetBone(*BoneIndex)->CurrentMatrix;
		uint32 Size = Bone->Weights.GetCount();
		weight_word const *Weight = Bone->Weights.Begin();
		Multiply(Current.Matrix, Bone->FromRest.Matrix, Bone->Matrix);
		Multiply(Bone->Matrix, Bone->FromRest.Position, Bone->Position);
		Bone->Position[0] += Current.Position[0];
		Bone->Position[1] += Current.Position[1];
		Bone->Position[2] += Current.Position[2];
		if (Size) {
			if (PointsWanted) {
				AddWeighted(Bone->Position, Bone->Matrix, Weight, FromPoints, ToPoints, Size);
			}
			if (NormalsWanted) {
				AddWeighted(Nowhere, Bone->Matrix, Weight, FromNormals, ToNormals, Size);
			}
		}
	}
	if (PointsWanted) {
		if (IsRigid()) {
			DeformPoints(0, Points.GetCount(), FromPoints, ToPoints);
		} else if (Weights.GetCount()) {
			DeformPoints(WeightedCount, FromPoints, Weights.Begin(), ToPoints);
			CopyPoints(WeightedCount, Copies.Begin(), ToPoints);
		}
	}
	if (NormalsWanted) {
		if (IsRigid()) {
			DeformNormals(0, Normals.GetCount(), FromNormals, ToNormals);
		} else if (NormalWeights.GetCount()) {
			DeformNormals(Normals.GetCount(), FromNormals, NormalWeights.Begin(), ToNormals);
		}
		if (Normalized) {
			Normalize(NewNormals.Begin(), PointCount);
		}
	}
}
