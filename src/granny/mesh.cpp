// granny.dll 0x29d60-0x2b150. File and function names are ours.
#include "granny/mesh_binding.h"
#include <math.h>
#include "granny/skeleton.h"
#include "granny/text.h"

bool mesh::IsRigid() const { return WeightedCount == 0 && Bones.GetCount() < 2; }

mesh_bone::mesh_bone() {}

mesh_bone::~mesh_bone() {}

void mesh::FindHeaviestBones(mesh_binding const &Binding, array<uint32> &BoneOfPoint)
{
	uint32 PointCount = Points.GetCount();
	BoneOfPoint.Allocate(PointCount, false);
	if (Weights.GetCount()) {
		weight_word const *Weight = Weights.Begin();
		uint32 const *Copy = Copies.Begin();
		for (uint32 Point = 0; Point < WeightedCount; ++Point) {
			real32 Heaviest = 0.0f;
			BoneOfPoint[Point] = 0;
			uint32 Count = (Weight++)->Number;
			while (Count--) {
				uint32 Bone = (Weight++)->Number;
				real32 ThisWeight = (Weight++)->Weight;
				if (Heaviest < ThisWeight) {
					Heaviest = ThisWeight;
					BoneOfPoint[Point] = Binding.BoneIndices[Bone];
				}
			}
			uint32 CopyCount = *Copy++;
			while (CopyCount--) {
				uint32 Gap = *Copy++;
				BoneOfPoint[Point + Gap] = BoneOfPoint[Point];
			}
		}
	} else {
		array<real32> Heaviest(PointCount, false);
		for (uint32 Index = 0; Index < PointCount; ++Index) {
			Heaviest[Index] = 0.0f;
			BoneOfPoint[Index] = 0;
		}
		uint32 const *BoneIndex = &Binding.BoneIndices[0];
		for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone, ++BoneIndex) {
			uint32 Size = Bone->Weights.GetCount();
			weight_word const *Weight = Bone->Weights.Begin();
			uint32 Point = 0;
			while (Size) {
				uint32 Gap = (Weight++)->Number;
				uint32 Count = (Weight++)->Number;
				Size -= Count + 2;
				Point += Gap;
				while (Count--) {
					real32 ThisWeight = (Weight++)->Weight;
					if (ThisWeight > Heaviest[Point]) {
						Heaviest[Point] = ThisWeight;
						BoneOfPoint[Point] = *BoneIndex;
					}
					++Point;
				}
			}
		}
	}
}

static void AddWeighted(vector3 const &Position, matrix3 const &Matrix, weight_word const *Weights, vector3 const *From, vector3 *To, uint32 Size)
{
	while (Size) {
		uint32 Gap = (Weights++)->Number;
		uint32 Count = (Weights++)->Number;
		Size -= Count + 2;
		From += Gap;
		To += Gap;
		while (Count--) {
			real32 X = (*From)[0];
			real32 Y = (*From)[1];
			real32 Z = (*From)[2];
			real32 Weight = Weights->Weight;
			(*To)[0] += (((Matrix[0][0] * X) + Matrix[0][1] * Y) + Matrix[0][2] * Z + Position[0]) * Weight;
			(*To)[1] += (((Matrix[1][0] * X) + Matrix[1][1] * Y) + Matrix[1][2] * Z + Position[1]) * Weight;
			(*To)[2] += (((Matrix[2][0] * X) + Matrix[2][1] * Y) + Matrix[2][2] * Z + Position[2]) * Weight;
			++From;
			++Weights;
			++To;
		}
	}
}

void mesh::DeformPoints(uint32 Count, vector3 const *From, weight_word const *PointWeights, vector3 *To)
{
	weight_word const *Weight = PointWeights;
	while (Count--) {
		uint32 BoneCount = (Weight++)->Number;
		real32 SumX = 0.0f;
		real32 SumY = 0.0f;
		real32 SumZ = 0.0f;
		real32 X = (*From)[0];
		real32 Y = (*From)[1];
		real32 Z = (*From)[2];
		++From;
		while (BoneCount--) {
			mesh_bone const &Bone = Bones[(Weight++)->Number];
			real32 ThisWeight = (Weight++)->Weight;
			SumX += (((Bone.Matrix[0][0] * X) + Bone.Matrix[0][1] * Y) + Bone.Matrix[0][2] * Z + Bone.Position[0]) * ThisWeight;
			SumY += (((Bone.Matrix[1][0] * X) + Bone.Matrix[1][1] * Y) + Bone.Matrix[1][2] * Z + Bone.Position[1]) * ThisWeight;
			SumZ += (((Bone.Matrix[2][0] * X) + Bone.Matrix[2][1] * Y) + Bone.Matrix[2][2] * Z + Bone.Position[2]) * ThisWeight;
		}
		(*To)[0] = SumX;
		(*To)[1] = SumY;
		(*To)[2] = SumZ;
		++To;
	}
}

void mesh::DeformPoints(uint32 BoneNumber, uint32 Count, vector3 const *From, vector3 *To)
{
	while (Count--) {
		mesh_bone const &Bone = Bones[BoneNumber];
		real32 X = (*From)[0];
		real32 Y = (*From)[1];
		real32 Z = (*From)[2];
		(*To)[0] = ((Bone.Matrix[0][0] * X) + Bone.Matrix[0][1] * Y) + Bone.Matrix[0][2] * Z + Bone.Position[0];
		(*To)[1] = ((Bone.Matrix[1][0] * X) + Bone.Matrix[1][1] * Y) + Bone.Matrix[1][2] * Z + Bone.Position[1];
		(*To)[2] = ((Bone.Matrix[2][0] * X) + Bone.Matrix[2][1] * Y) + Bone.Matrix[2][2] * Z + Bone.Position[2];
		++From;
		++To;
	}
}

void mesh::DeformNormals(uint32 BoneNumber, uint32 Count, vector3 const *From, vector3 *To)
{
	while (Count--) {
		matrix3 const &Matrix = Bones[BoneNumber].Matrix;
		real32 X = (*From)[0];
		real32 Y = (*From)[1];
		real32 Z = (*From)[2];
		(*To)[0] = ((Matrix[0][0] * X) + Matrix[0][1] * Y) + Matrix[0][2] * Z;
		(*To)[1] = ((Matrix[1][0] * X) + Matrix[1][1] * Y) + Matrix[1][2] * Z;
		(*To)[2] = ((Matrix[2][0] * X) + Matrix[2][1] * Y) + Matrix[2][2] * Z;
		++From;
		++To;
	}
}

void mesh::Transform(vector3 const &Offset, matrix3 const &Matrix)
{
	matrix3 InverseMatrix = Inverse(Matrix);
	matrix3 NormalMatrix = Transpose(InverseMatrix);
	for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone) {
		Bone->FromRest.ChangeBasis(Matrix, InverseMatrix);
	}
	for (uint32 Index = 0; Index < Points.GetCount(); ++Index) {
		vector3 &Point = Points[Index];
		vector3 &Normal = Normals[Index];
		Point = Multiply(Matrix, Point) + Offset;
		Normal = Multiply(NormalMatrix, Normal);
	}
	if (Determinant(Matrix) < 0.0f) {
		for (uint32 List = 0; List < Triangles.GetCount(); ++List) {
			array<uint16> &Corners = Triangles[List];
			for (uint32 Index = 0; Index < Corners.GetCount(); Index += 3) {
				uint16 First = Corners[Index];
				Corners[Index] = Corners[Index + 1];
				Corners[Index + 1] = First;
			}
		}
	}
}

void mesh::DeformNormals(uint32 Count, vector3 const *From, weight_word const *const *WeightOfNormal, vector3 *To)
{
	while (Count--) {
		weight_word const *Weight = *WeightOfNormal++;
		uint32 BoneCount = (Weight++)->Number;
		real32 SumX = 0.0f;
		real32 SumY = 0.0f;
		real32 SumZ = 0.0f;
		real32 X = (*From)[0];
		real32 Y = (*From)[1];
		real32 Z = (*From)[2];
		++From;
		while (BoneCount--) {
			uint32 BoneNumber = (Weight++)->Number;
			real32 ThisWeight = (Weight++)->Weight;
			matrix3 const &Matrix = Bones[BoneNumber].Matrix;
			SumX += (((Matrix[0][0] * X) + Matrix[0][1] * Y) + Matrix[0][2] * Z) * ThisWeight;
			SumY += (((Matrix[1][0] * X) + Matrix[1][1] * Y) + Matrix[1][2] * Z) * ThisWeight;
			SumZ += (((Matrix[2][0] * X) + Matrix[2][1] * Y) + Matrix[2][2] * Z) * ThisWeight;
		}
		To->E[0] = SumX;
		To->E[1] = SumY;
		To->E[2] = SumZ;
		++To;
	}
}

void mesh::CopyPoints(uint32 Count, uint32 const *Copy, vector3 *Point)
{
	while (Count--) {
		uint32 CopyCount = *Copy++;
		if (CopyCount) {
			real32 X = (*Point)[0];
			real32 Y = (*Point)[1];
			real32 Z = (*Point)[2];
			while (CopyCount--) {
				vector3 &To = Point[*Copy++];
				To[0] = X;
				To[1] = Y;
				To[2] = Z;
			}
		}
		++Point;
	}
}

// Rows of A times B.
inline void MultiplyRows(vector3 const *A, matrix3 const &B, vector3 *Result)
{
	for (uint32 Row = 0; Row < 3; ++Row) {
		(*Result)[0] = ((*A)[0] * B[0][0] + (*A)[1] * B[1][0] + (*A)[2] * B[2][0]);
		(*Result)[1] = ((*A)[0] * B[0][1] + (*A)[1] * B[1][1] + (*A)[2] * B[2][1]);
		(*Result)[2] = ((*A)[0] * B[0][2] + (*A)[1] * B[1][2] + (*A)[2] * B[2][2]);
		++A;
		++Result;
	}
}

inline void MultiplyColumn(real32 const *A, real32 const *B, real32 *Result)
{
	real32 X = B[0];
	real32 Y = B[1];
	real32 Z = B[2];
	for (uint32 Row = 0; Row < 3; ++Row) {
		*Result++ = A[0] * X + A[1] * Y + A[2] * Z;
		A += 3;
	}
}

// Near: 5 of 856 bytes differ. In the third column of the product the original multiplies B[2][2] by A[2], ours A[2] by B[2][2], one addition
// earlier. The order of terms and factors in the text has no effect; about 36,000 spellings of the product and of the lines around it.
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
		if (PointCount > NewPoints.GetCount()) {
			NewPoints.Allocate(PointCount, false);
		}
		MemorySet(NewPoints.Begin(), 0, PointCount * sizeof(vector3));
		FromPoints = Points.Begin();
		ToPoints = NewPoints.Begin();
	}
	if (NormalsWanted) {
		if (PointCount > NewNormals.GetCount()) {
			NewNormals.Allocate(PointCount, false);
		}
		MemorySet(NewNormals.Begin(), 0, PointCount * sizeof(vector3));
		FromNormals = Normals.Begin();
		ToNormals = NewNormals.Begin();
	}
	uint32 const *BoneIndex = Binding.BoneIndices.Begin();
	vector3 Nowhere(0.0f, 0.0f, 0.0f);
	for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone, ++BoneIndex) {
		bone *Source = Skeleton->GetBone(*BoneIndex);
		array<weight_word> const &List = Bone->Weights;
		uint32 Size = List.GetCount();
		matrix_transform const &FromRest = Bone->FromRest;
		weight_word const *Weight = List.Begin();
		matrix_transform const &Current = Source->CurrentMatrix;
		MultiplyRows((vector3 const *)&Current.Matrix, FromRest.Matrix, (vector3 *)&Bone->Matrix);
		MultiplyColumn(Bone->Matrix[0], &FromRest.Position[0], &Bone->Position[0]);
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

mesh::mesh() : WeightedCount(0) {}

mesh::~mesh() {}
