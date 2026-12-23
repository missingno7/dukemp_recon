// granny.dll 0x11a30: builds a mesh from a shape. In the original it belongs to the same unit as skeleton_reader.cpp; it stands apart here
// because our version still differs in 29 bytes and its presence changes the registers of ReadComponent there.
#include <math.h>
#include "granny/section_0d00.h"
#include "granny/skeleton_reader.h"

// Written this way round because the first comparison of the box code needs it.
inline real32 Maximum(real32 A, real32 B) { return B > A ? B : A; }

// Expanded in ReadShape. That these two are functions of their own follows from the inlining budget of ReadShape only (HYPOTHESIS).
inline uint32 CountTriangles(triangle_groups &Groups, uint32 Index)
{
	uint32 Count = 0;
	for (uint32 Each = 0; Each < Groups.GetCount(); ++Each) {
		triangle_group *Group = Groups.GetGroup(Each);
		if (Group && Index == Group->GetPart()) {
			Count += Group->GetCount();
		}
	}
	return Count;
}

inline uint32 WriteCopies(growing_array<uint32> &Chain, uint32 Point, uint32 *&Copy)
{
	uint32 Count = 0;
	for (uint32 Next = Chain[Point]; Next < Unused; Next = Chain[Next]) {
		*Copy++ = Next - Point;
		++Count;
	}
	return Count;
}

void ReadShape(granny_file &File, skeleton &Skeleton, mesh_store &Meshes, triangle_groups &Groups, section_0c00 &Source, uint32 Index, shape &Shape, texture_map &Textures)
{
	owned_pointer<mesh> Mesh(true, false, new mesh);
	skeleton_mesh SkeletonMesh(Meshes.Meshes->Add(Mesh));
	section_0c03 *Boxes = Source.GetSecond(Index);
	uint32 CornerCount = CountTriangles(Groups, Index);
	uint32 TriangleCount = Shape.GetTriangleCount();
	Mesh.GetPointer()->field_38.Allocate(TriangleCount * 3);
	uint16 *Corner = Mesh.GetPointer()->field_38.Begin();
	for (uint32 Triangle = 0; Triangle < TriangleCount; ++Triangle) {
		*Corner++ = (uint16)Shape.GetPointNumber(Triangle, 0);
		*Corner++ = (uint16)Shape.GetPointNumber(Triangle, 1);
		*Corner++ = (uint16)Shape.GetPointNumber(Triangle, 2);
	}
	uint32 PointCount = 0;
	point_lists *Points = Shape.GetPoints(0);
	if (Points) {
		uint32 Room = Points->GetPointCount() + CornerCount * 3;
		Mesh.GetPointer()->Points.Allocate(Room);
		Mesh.GetPointer()->Normals.Allocate(Room);
		Mesh.GetPointer()->field_28.Allocate(Room);
		Mesh.GetPointer()->field_30.Allocate(Room);
		growing_array<uint32> Chain(Room, Unused);
		PointCount = Points->GetPointCount();
		Mesh.GetPointer()->field_68.Allocate(Groups.GetCount());
		Mesh.GetPointer()->field_68.Fill(0);
		for (uint32 GroupIndex = 0; GroupIndex < Groups.GetCount(); ++GroupIndex) {
			triangle_group *Group = Groups.GetGroup(GroupIndex);
			if (Group && Index == Group->GetPart()) {
				section_0d00 *Material = File.GetMaterial(Group->GetMaterial());
				if (Material) {
					Mesh.GetPointer()->Triangles.Append(array<uint16>());
					Mesh.GetPointer()->Triangles.Last().Allocate(Group->GetCount() * 3);
					++Skeleton.field_5c;
					uint32 Set;
					uint32 Texture;
					uint32 field_8;
					if (Material->GetNumbers(Set, Texture, field_8)) {
						SkeletonMesh.Textures.Append(*Textures.Find(Texture));
						AddTriangles(*Mesh.GetPointer(), Chain, *Group, Shape, *Points, true, field_8, vector3(Zero), true, Set, vector3(Zero), Mesh.GetPointer()->Triangles.Last().Begin(), PointCount);
					} else {
						SkeletonMesh.Textures.Append(*Textures.Find(0));
						vector4 Color(1.0f, 1.0f, 1.0f, 1.0f);
						Material->GetColor(Color);
						AddTriangles(*Mesh.GetPointer(), Chain, *Group, Shape, *Points, false, 0, vector3(0.0f, 0.0f, 0.0f), false, 0, vector3(Color.E[0], Color.E[1], Color.E[2]), Mesh.GetPointer()->Triangles.Last().Begin(), PointCount);
					}
				}
			}
		}
		Mesh.GetPointer()->Points.Resize(PointCount, true);
		Mesh.GetPointer()->Normals.Resize(PointCount, true);
		Mesh.GetPointer()->field_28.Resize(PointCount, true);
		Mesh.GetPointer()->field_30.Resize(PointCount, true);
		for (uint32 BoxIndex = 0; BoxIndex < Boxes->GetCount(); ++BoxIndex) {
			section_0c0a *Box = Boxes->GetPart(BoxIndex);
			bone &Bone = Skeleton.Bones[Box->Get0()];
			real32 Size = Box->Get4();
			Bone.field_c = Maximum(Size, Bone.field_c);
			vector3 const &From = Box->Get8();
			vector3 const &To = Box->Get14();
			for (uint32 Axis = 0; Axis < 3; ++Axis) {
				if (From[Axis] < To[Axis]) {
					Bone.field_10[Axis] = Maximum(Bone.field_10[Axis], (real32)fabs(From[Axis]));
					Bone.field_10[Axis] = Maximum(Bone.field_10[Axis], (real32)fabs(To[Axis]));
				}
			}
			Mesh.GetPointer()->Bones.Append(mesh_bone());
			mesh_bone &MeshBone = Mesh.GetPointer()->Bones.Last();
			MeshBone.Name = Bone.Name;
			MeshBone.FromRest = Bone.RestMatrix;
			MeshBone.FromRest.Rotation = Conjugate(MeshBone.FromRest.Rotation);
			MeshBone.FromRest.Position = -MeshBone.FromRest.Position;
			MeshBone.FromRest.Matrix = Inverse(MeshBone.FromRest.Matrix);
		}
		uint32 WeightedCount = Shape.GetWeightedCount();
		if (WeightedCount) {
			Mesh.GetPointer()->WeightedCount = Shape.GetWeightedCount();
			Shape.CopyWeights(Mesh.GetPointer()->Weights);
			Mesh.GetPointer()->Copies.Allocate(PointCount);
			Mesh.GetPointer()->NormalWeights.Allocate(PointCount);
			uint32 *Copy = Mesh.GetPointer()->Copies.Begin();
			for (uint32 Point = 0; Point < WeightedCount; ++Point) {
				uint32 *CopyCount = Copy++;
				*CopyCount = WriteCopies(Chain, Point, Copy);
				uint32 Offset = Shape.GetWeightOffset(Point);
				weight_word *Weights = &Mesh.GetPointer()->Weights[Offset];
				for (uint32 Each = Point; Each < Unused; Each = Chain[Each]) {
					Mesh.GetPointer()->NormalWeights[Each] = Weights;
				}
			}
		}
	}
	Skeleton.Meshes.Append(SkeletonMesh);
}
