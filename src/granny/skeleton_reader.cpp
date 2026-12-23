// granny.dll 0x111d0-0x15240: builds a skeleton and its meshes from the sections of a file. File, function and type names are ours.
#include "granny/skeleton.h"
#include "granny/section.h"
#include "granny/text.h"

// The data of the sections as they lie in the file.
struct skeleton_data {                                           // 0xca5e0400
	uint32 field_0;                                              // 0x00
	uint32 BoneCount;                                            // 0x04
	uint32 MeshCount;                                            // 0x08
	uint32 Names[3];                                             // 0x0c, numbers of strings
};

struct bone_data {                                               // 0xca5e0500
	uint32 Index;                                                // 0x00
	uint32 ParentIndex;                                          // 0x04
	uint32 Names[3];                                             // 0x08
	vector3 Position;                                            // 0x14
	quaternion Rotation;                                         // 0x20
	vector3 Scale[3];                                            // 0x30
};

struct bone_box_data {                                           // 0xca5e0502
	uint32 field_0;                                              // 0x00
	uint32 field_4[3];                                           // 0x04
	vector3 field_10;                                            // 0x10
};

struct mesh_data {                                               // 0xca5e0600
	uint32 field_0;                                              // 0x00
	uint32 PointCount;                                           // 0x04
	uint32 field_8;                                              // 0x08
	uint32 Names[3];                                             // 0x0c
};

struct weight_data {                                             // 0xca5e0700
	weight_word const *GetWeights() const { return Weights; }

	uint32 BoneIndex;                                            // 0x00
	uint32 Count;                                                // 0x04
	weight_word Weights[1];                                      // 0x08
};

struct component_data {                                          // 0xca5e0800, one coordinate of all points
	real32 const *GetValues() const { return Values; }

	uint32 Kind;                                                 // 0x00, the array in the high byte, the coordinate below it
	uint32 Count;                                                // 0x04
	real32 Values[1];                                            // 0x08
};

struct triangle_data {                                           // 0xca5e0900
	uint32 const *GetValues() const { return Values; }

	uint32 Kind;                                                 // 0x00
	uint32 Count;                                                // 0x04
	uint32 Values[1];                                            // 0x08
};

struct mesh_store {
	collection<mesh> *Meshes;                                    // 0x00
};

class texture_map {                                              // 12 bytes, from the numbers in the file to textures
public:
	texture_map();                                               // 0x297f0
	~texture_map();                                              // 0x29810
	reference<texture> *Find(uint32 Number);                     // 0x29790

private:
	void *Root;                                                  // 0x00
	uint32 field_4;                                              // 0x04
	bool field_8;                                                // 0x08
};

struct texture_store {
	bool Read(section const &Section, texture_map &Textures);    // 0x28850
};

uint32 ReadBone(skeleton &Skeleton, section const &Section, bone_data const &Data); // 0x13050

void ReadBoneBox(skeleton &Skeleton, uint32 BoneIndex, bone_box_data const &Data)
{
	bone &Bone = Skeleton.Bones[BoneIndex];
	Bone.field_c = Data.field_0;
	Bone.field_10[0] = Data.field_10[0];
	Bone.field_10[1] = Data.field_10[1];
	Bone.field_10[2] = Data.field_10[2];
}

uint32 ReadMesh(skeleton &Skeleton, mesh_store &Meshes, section const &Section, mesh_data const &Data)
{
	owned_pointer<mesh> Mesh(true, false, new mesh);
	Mesh.GetPointer()->Points.Allocate(Data.PointCount);
	Mesh.GetPointer()->field_0 = Section.GetString(Data.Names[0]);
	Mesh.GetPointer()->field_4 = Section.GetString(Data.Names[1]);
	Mesh.GetPointer()->field_8 = Section.GetString(Data.Names[2]);
	Skeleton.Meshes.Append(skeleton_mesh(Meshes.Meshes->Add(Mesh)));
	return Skeleton.Meshes.GetCount() - 1;
}

void ReadWeights(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, weight_data const &Data)
{
	lock<mesh> Lock(Skeleton.Meshes[MeshIndex].Mesh);
	mesh *Mesh = Lock.GetObject();
	if (Data.Count > 0 && Data.BoneIndex < Skeleton.Bones.GetCount()) {
		Mesh->Bones.Append(mesh_bone());
		mesh_bone &Bone = Mesh->Bones.Last();
		Bone.Name = Skeleton.Bones[Data.BoneIndex].Name;
		Bone.FromRest = Skeleton.Bones[Data.BoneIndex].RestMatrix;
		Bone.FromRest.Rotation = Conjugate(Bone.FromRest.Rotation);
		Bone.FromRest.Position = -Bone.FromRest.Position;
		Bone.FromRest.Matrix = Inverse(Bone.FromRest.Matrix);
		Bone.Weights.Allocate(Data.Count);
		MemoryCopy(Bone.Weights.Begin(), Data.GetWeights(), Bone.Weights.GetCount() * sizeof(weight_word));
	}
}

void ReadComponent(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, component_data const &Data)
{
	lock<mesh> Lock(Skeleton.Meshes[MeshIndex].Mesh);
	array<mesh_point> *Points = 0;
	switch (Data.Kind & 0xff000000) {
		case 0x00000000: Points = &Lock.GetObject()->Points; break;
		case 0x01000000: Points = &Lock.GetObject()->Normals; break;
		case 0x02000000: Points = &Lock.GetObject()->field_28; break;
		case 0x03000000: Points = &Lock.GetObject()->field_30; break;
	}
	if (Points) {
		uint32 Count = Data.Count;
		uint32 Component = Data.Kind & 0x00ffffff;
		if (Count > 0 && Component < 3) {
			if (Points->GetCount() != Data.Count) {
				Points->Allocate(Data.Count);
			}
			real32 *To = Points->Begin()->E;
			To += Component;
			real32 const *From = Data.GetValues();
			for (uint32 Index = 0; Index < Data.Count; ++Index) {
				*To = *From++;
				To += 3;
			}
		}
	}
}

void ReadTriangles(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, texture_map &Textures, triangle_data const &Data)
{
	lock<mesh> Lock(Skeleton.Meshes[MeshIndex].Mesh);
	mesh *Mesh = Lock.GetObject();
	uint32 const *Value = Data.GetValues();
	uint32 Number = Data.Kind & 0x00ffffff;
	switch (Data.Kind & 0xff000000) {
		case 0x00000000: {
			Mesh->field_38.Allocate(Data.Count);
			uint16 *To = Lock.GetObject()->field_38.Begin();
			for (uint32 Index = 0; Index < Data.Count; ++Index) {
				To[Index] = (uint16)Value[Index];
			}
			break;
		}
		case 0x01000000: {
			reference<texture> *Texture = Textures.Find(Number);
			if (Data.Count > 0 && Texture) {
				Mesh->Triangles.SetCount(Mesh->Triangles.GetCount() + 1);
				Mesh->field_68.Allocate(Mesh->Triangles.GetCount() + 1);
				Mesh->field_68.Fill(0);
				Mesh->Triangles.Last().Allocate(Data.Count * 3);
				for (uint32 Index = 0; Index < Data.Count; ++Index) {
					uint16 const *Corner = &Mesh->field_38[Data.GetValues()[Index] * 3];
					Mesh->Triangles.Last()[Index * 3] = Corner[0];
					Mesh->Triangles.Last()[Index * 3 + 1] = Corner[1];
					Mesh->Triangles.Last()[Index * 3 + 2] = Corner[2];
				}
				++Skeleton.field_5c;
				Skeleton.Meshes[MeshIndex].Textures.Append(*Texture);
			}
			break;
		}
	}
}

bool ReadSkeleton(skeleton &Skeleton, mesh_store &Meshes, texture_store &Textures, string_table &Strings, section const &Section)
{
	texture_map TextureMap;
	uint32 MeshIndex = 0;
	uint32 BoneIndex = 0;
	{
		for (section Child = Section; Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0200:
					Strings.Read(*(string_table_data const *)Child.GetData());
					break;
				case 0xCA5E0400: {
					skeleton_data const &Data = *(skeleton_data const *)Child.GetData();
					Skeleton.Bones.SetCount(Data.BoneCount);
					Skeleton.Meshes.Reserve(Data.MeshCount);
					Skeleton.field_0 = Child.GetString(Data.Names[0]);
					Skeleton.field_4 = Child.GetString(Data.Names[1]);
					Skeleton.field_8 = Child.GetString(Data.Names[2]);
					break;
				}
				case 0xCA5E0300:
				case 0xCA5E0302:
					Textures.Read(Child.GetDescendants(), TextureMap);
					break;
				case 0xCA5E0500:
					BoneIndex = ReadBone(Skeleton, Child, *(bone_data const *)Child.GetData());
					break;
				case 0xCA5E0502:
					ReadBoneBox(Skeleton, BoneIndex, *(bone_box_data const *)Child.GetData());
					break;
				case 0xCA5E0600:
					MeshIndex = ReadMesh(Skeleton, Meshes, Child, *(mesh_data const *)Child.GetData());
					break;
				case 0xCA5E0700:
					ReadWeights(Skeleton, MeshIndex, Meshes, *(weight_data const *)Child.GetData());
					break;
				case 0xCA5E0800:
					ReadComponent(Skeleton, MeshIndex, Meshes, *(component_data const *)Child.GetData());
					break;
				case 0xCA5E0900:
					ReadTriangles(Skeleton, MeshIndex, Meshes, TextureMap, *(triangle_data const *)Child.GetData());
					break;
			}
		}
	}
	for (uint32 Index = 0; Index < Skeleton.Meshes.GetCount(); ++Index) {
		lock<mesh> Lock(Skeleton.Meshes[Index].Mesh);
		Skeleton.Meshes[Index].Binding.Build(*Lock.GetObject(), &Skeleton);
	}
	return true;
}
