// granny 0x2a050 (src/granny/mesh.cpp, in front of AddWeighted): 512 bytes instead of 518, 2 compiles; same steps, registers differ (the original keeps the bone index pointer in memory).
#include "granny/mesh_binding.h"
#include "granny/text.h"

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
				BoneOfPoint[Point + *Copy++] = BoneOfPoint[Point];
			}
		}
	} else {
		array<real32> Heaviest(PointCount, false);
		for (uint32 Index = 0; Index < PointCount; ++Index) {
			Heaviest[Index] = 0.0f;
			BoneOfPoint[Index] = 0;
		}
		uint32 const *BoneIndex = Binding.BoneIndices.Begin();
		for (mesh_bone *Bone = Bones.Begin(); Bone != Bones.End(); ++Bone, ++BoneIndex) {
			uint32 Size = Bone->Weights.GetCount();
			weight_word const *Weight = Bone->Weights.Begin();
			uint32 Point = 0;
			while (Size) {
				Point += (Weight++)->Number;
				uint32 Count = (Weight++)->Number;
				Size -= Count + 2;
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
