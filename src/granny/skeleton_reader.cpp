// granny.dll 0x111d0-0x15240: builds a skeleton and its meshes from the sections of a file. File, function and type names are ours.
#include <math.h>
#include "granny/section_file.h"
#include "granny/section_0505.h"
#include "granny/file_origin.h"
#include "granny/section_0d00.h"
#include "granny/skeleton_reader.h"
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
	real32 Position[3];                                          // 0x14
	real32 Rotation[4];                                          // 0x20
	real32 Scale[9];                                             // 0x30
};

struct bone_box_data {                                           // 0xca5e0502
	real32 field_0;                                              // 0x00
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

extern char const *const ObjectName;                             // 0x5f340, "__ObjectName"
extern char const *const FileName;                               // 0x5f344, "__FileName"
extern char const *const Description;                            // 0x5f348, "__Description"

char const *const ObjectName = "__ObjectName";
char const *const FileName = "__FileName";
char const *const Description = "__Description";

bool ReadSkeleton(mesh_store &Meshes, skeleton &Skeleton, texture_store &Textures, granny_file &File);
void ReadBones(skeleton &Skeleton, granny_file &File, section_0c00 &Source);
uint32 FindPoint(mesh &Mesh, growing_array<uint32> &Chain, uint32 &PointCount, uint32 Index, vector3 const &Point, vector3 const &Normal, vector3 const &First, vector3 const &Second);
bool IsSamePoint(mesh &Mesh, uint32 Index, vector3 const &Point, vector3 const &Normal, vector3 const &First, vector3 const &Second);
bool operator==(vector3 A, vector3 B);
bool ReadSkeleton(skeleton &Skeleton, mesh_store &Meshes, texture_store &Textures, string_table &Strings, section const &Section);
uint32 ReadBone(skeleton &Skeleton, section const &Section, bone_data const &Data);
void ReadBoneBox(skeleton &Skeleton, uint32 BoneIndex, bone_box_data const &Data);
uint32 ReadMesh(skeleton &Skeleton, mesh_store &Meshes, section const &Section, mesh_data const &Data);
void ReadWeights(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, weight_data const &Data);
void ReadComponent(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, component_data const &Data);
void ReadTriangles(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, texture_map &Textures, triangle_data const &Data);


bool ReadSkeleton(mesh_store &Meshes, skeleton &Skeleton, texture_store &Textures, section_file &File)
{
	bool Result = false;
	if (File.GetEntryCount() != 0) {
		if (File.GetEntry(0)->Type == 0xCA5E0100) {
			File.Load(0);
			bool Ready = File.IsGood() && File.IsLoaded();
			if (!Ready) {
				return false;
			}
			string_table Strings;
			Result = ReadSkeleton(Skeleton, Meshes, Textures, Strings, section(&File, &Strings, false));
		} else {
			granny_file Contents;
			Contents.Read(File, 0x3fe);
			Result = ReadSkeleton(Meshes, Skeleton, Textures, Contents);
		}
	}
	return Result;
}

bool ReadSkeleton(mesh_store &Meshes, skeleton &Skeleton, texture_store &Textures, granny_file &File)
{
	bool Result = false;
	matrix3 const &Axes = File.GetOrigin().GetAxes();
	vector3 const &Origin = File.GetOrigin().GetOrigin();
	Skeleton.field_7c = Origin;
	Skeleton.field_88 = Axes;
	texture_map TextureMap;
	Textures.Read(File, TextureMap);
	triangle_groups *Groups = File.GetTriangles(1);
	if (Groups) {
		section_0c00 *Source = File.GetSkeleton(Groups->GetNumber());
		if (Source) {
			ReadBones(Skeleton, File, *Source);
			Result = true;
			for (uint32 Index = 0; Index < Source->GetSecondCount(); ++Index) {
				section_0c03 *Part = Source->GetSecond(Index);
				if (Part) {
					shape *Shape = File.GetShape(Part->Get0());
					if (Shape) {
						ReadShape(File, Skeleton, Meshes, *Groups, *Source, Index, *Shape, TextureMap);
					}
				}
			}
		}
	}
	for (uint32 Index = 0; Index < Skeleton.Meshes.GetCount(); ++Index) {
		lock<mesh> Lock(Skeleton.Meshes[Index].Mesh);
		Skeleton.Meshes[Index].Binding.Build(*Lock.GetObject(), &Skeleton);
	}
	return Result;
}

inline char const *GetObjectName(granny_file &File, uint32 Object) { return FindStandardValue(File, Object, ObjectName); }
inline char const *GetFileName(granny_file &File, uint32 Object) { return FindStandardValue(File, Object, FileName); }
inline char const *GetDescription(granny_file &File, uint32 Object) { return FindStandardValue(File, Object, Description); }

void ReadBones(skeleton &Skeleton, granny_file &File, section_0c00 &Source)
{
	section_0c08 *Names = Source.GetFirst(0);
	if (Names) {
		section_0505 *Bones = File.GetBones(Names->Get0());
		if (Bones) {
			Skeleton.Bones.SetCount(Bones->GetCount());
			for (uint32 Index = 0; Index < Bones->GetCount(); ++Index) {
				section_0506 *Part = Bones->GetPart(Index);
				bone &Bone = Skeleton.Bones[Index];
				transform &Rest = Bone.Rest;
				Rest.Position = vector3(Part->GetPosition());
				Rest.Rotation = quaternion(Part->GetRotation());
				Rest.Scale = matrix3(Part->GetScale());
				uint32 ParentIndex = Part->GetParent();
				if (ParentIndex > Skeleton.GetBoneCount()) {
					ParentIndex = 0;
				}
				if (ParentIndex == Index) {
					Skeleton.RootIndex = Index;
					Bone.ParentIndex = Index;
					Skeleton.Placement = Rest;
				} else {
					bone &Parent = Skeleton.Bones[ParentIndex];
					Bone.ParentIndex = ParentIndex;
					Bone.NextSibling = Parent.FirstChild;
					Parent.FirstChild = Index;
				}
				uint32 Number = Names->GetNumber(Index);
				Bone.Name = GetObjectName(File, Number);
				Bone.field_4 = GetFileName(File, Number);
				Bone.field_8 = GetDescription(File, Number);
			}
		}
	}
	for (uint32 Each = 0; Each < Skeleton.GetBoneCount(); ++Each) {
		Skeleton.GetBone(Each)->Start(Skeleton);
	}
}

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
			// The parentheses are needed: without them the compiler orders one load differently.
			for (uint32 Axis = 0; Axis < 3; ++Axis) {
				if (From[Axis] < To[Axis]) {
					real32 const &Low = From[Axis];
					real32 const &High = To[Axis];
					Bone.field_10[Axis] = (Maximum(Bone.field_10[Axis], ((real32)fabs(Low))));
					Bone.field_10[Axis] = (Maximum(Bone.field_10[Axis], ((real32)fabs(High))));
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

void AddTriangles(mesh &Mesh, growing_array<uint32> &Chain, triangle_group &Group, shape &Shape, point_lists &Points, bool HasFirst, uint32 First, vector3 const &NewFirst, bool HasSecond, uint32 Second, vector3 const &NewSecond, uint16 *Corners, uint32 &PointCount)
{
	vector3 DefaultSecond = NewSecond;
	vector3 DefaultFirst = NewFirst;
	uint32 FirstSource = 0;
	if (HasFirst) {
		real32 const *Constant = Group.GetConstant(First);
		if (Constant) {
			DefaultFirst = vector3(Constant);
			HasFirst = false;
		} else {
			FirstSource = Group.GetSource(First);
		}
	}
	uint32 SecondSource = 0;
	if (HasSecond) {
		real32 const *Constant = Group.GetConstant(Second);
		if (Constant) {
			DefaultSecond = vector3(Constant);
			HasSecond = false;
		} else {
			SecondSource = Group.GetSource(Second);
		}
	}
	for (uint32 Index = 0; Index < Group.GetCount(); ++Index) {
		uint32 Triangle = Group.GetTriangle(Index);
		for (uint32 Corner = 0; Corner < 3; ++Corner) {
			uint32 PointNumber = Shape.GetPointNumber(Triangle, Corner);
			uint32 NormalNumber = Shape.GetNormalNumber(Triangle, Corner);
			vector3 Point(Points.GetPoint(PointNumber));
			vector3 Normal(Points.GetNormal(NormalNumber));
			vector3 FirstValue = DefaultFirst;
			if (HasFirst) {
				FirstValue = vector3(Points.GetExtra(FirstSource, Group.GetCorner(Index, Corner, First)));
			}
			vector3 SecondValue = DefaultSecond;
			if (HasSecond) {
				SecondValue = vector3(Points.GetExtra(SecondSource, Group.GetCorner(Index, Corner, Second)));
			}
			*Corners++ = (uint16)FindPoint(Mesh, Chain, PointCount, PointNumber, Point, Normal, FirstValue, SecondValue);
		}
	}
}

uint32 FindPoint(mesh &Mesh, growing_array<uint32> &Chain, uint32 &PointCount, uint32 Index, vector3 const &Point, vector3 const &Normal, vector3 const &First, vector3 const &Second)
{
	while (!IsSamePoint(Mesh, Index, Point, Normal, First, Second)) {
		uint32 &Next = Chain[Index];
		if (Next < Unused) {
			Index = Next;
		} else {
			if (Next == LastOfChain) {
				Next = Index = PointCount++;
				Chain[Index] = LastOfChain;
			} else {
				Next = LastOfChain;
			}
			(vector3 &)Mesh.Points[Index] = Point;
			(vector3 &)Mesh.Normals[Index] = Normal;
			(vector3 &)Mesh.field_28[Index] = First;
			(vector3 &)Mesh.field_30[Index] = Second;
			break;
		}
	}
	return Index;
}

bool IsSamePoint(mesh &Mesh, uint32 Index, vector3 const &Point, vector3 const &Normal, vector3 const &First, vector3 const &Second)
{
	return Mesh.Points[Index] == Point && Mesh.Normals[Index] == Normal && Mesh.field_28[Index] == First && Mesh.field_30[Index] == Second;
}

bool operator==(vector3 A, vector3 B)
{
	return A[0] == B[0] && A[1] == B[1] && A[2] == B[2];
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

uint32 ReadBone(skeleton &Skeleton, section const &Section, bone_data const &Data)
{
	uint32 Index = Data.Index;
	bone &Bone = Skeleton.Bones[Index];
	Bone.Name = Section.GetString(Data.Names[0]);
	Bone.field_4 = Section.GetString(Data.Names[1]);
	Bone.field_8 = Section.GetString(Data.Names[2]);
	transform &Rest = Bone.Rest;
	Rest.Position = vector3(Data.Position);
	Rest.Rotation = quaternion(Data.Rotation);
	Rest.Scale = matrix3(Data.Scale);
	uint32 ParentIndex = Data.ParentIndex;
	if (Index == 0) {
		Bone.ParentIndex = Index;
		Skeleton.Placement = Bone.Rest;
	} else if (ParentIndex <= Index) {
		bone &Parent = Skeleton.Bones[ParentIndex];
		Bone.ParentIndex = ParentIndex;
		Bone.NextSibling = Parent.FirstChild;
		Parent.FirstChild = Index;
	}
	if (Index + 1 == Skeleton.Bones.GetCount()) {
		for (uint32 Each = 0; Each < Skeleton.GetBoneCount(); ++Each) {
			Skeleton.GetBone(Each)->Start(Skeleton);
		}
	}
	return Index;
}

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

// Near: 756 of 756 bytes, 0.925 of the instructions agree. The original loads Data.Count after the call of Find, ours before it; it keeps the mesh in esi and edi,
// ours in edi only; and it computes the address of Corner two instructions later. At least 2,500 combinations of these forms.
void ReadTriangles(skeleton &Skeleton, uint32 MeshIndex, mesh_store &, texture_map &Textures, triangle_data const &Data)
{
	lock<mesh> Lock(Skeleton.Meshes[MeshIndex].Mesh);
	mesh *Mesh = Lock.GetObject();
	uint32 const *Value = Data.GetValues();
	uint32 Number = Data.Kind & 0x00ffffff;
	switch (Data.Kind & 0xff000000) {
		case 0x00000000: {
			Lock.GetObject()->field_38.Allocate(Data.Count);
			uint16 *To = Mesh->field_38.Begin();
			for (uint32 Index = 0; Index < Data.Count; ++Index) {
				To[Index] = (uint16)Value[Index];
			}
			break;
		}
		case 0x01000000: {
			uint32 Count = Data.Count;
			reference<texture> *Texture = Textures.Find(Number);
			if (Count > 0 && Texture) {
				Mesh->Triangles.SetCount(Mesh->Triangles.GetCount() + 1);
				mesh &Target = *Lock.GetObject();
				Target.field_68.Allocate(Mesh->Triangles.GetCount() + 1);
				Target.field_68.Fill(0);
				Mesh->Triangles.Last().Allocate(Data.Count * 3);
				uint32 const *V = Data.GetValues();
				for (uint32 Index = 0; Index < Data.Count; ++Index, ++V) {
					uint32 Triangle = V[0];
					uint16 const *Corner = &Mesh->field_38[Triangle * 3];
					Mesh->Triangles.Last()[Index * 3 + 0] = Corner[0];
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
