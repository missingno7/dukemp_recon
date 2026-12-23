// granny.dll 0x15240-0x16de0: the skeleton and the product of two matrices. File and function names are ours.
#include "granny/vector_types.h"
#include "granny/skeleton.h"
#include "granny/controller.h"

skeleton_mesh *skeleton::GetFirstMesh()
{
	return Meshes.Begin();
}

skeleton_mesh *skeleton::GetEndMesh()
{
	return Meshes.End();
}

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

void skeleton::Forget(controller &Controller, skeleton *Other)
{
	if (this != Other) {
		if (field_70 == Other) {
			SetMaster(Controller, this);
		}
		if (field_74 == Other) {
			Detach(Controller);
		}
	}
}

bool skeleton::SetMaster(controller &Controller, skeleton *Master)
{
	field_70 = Master;
	for (skeleton_mesh *Mesh = GetFirstMesh(); Mesh != GetEndMesh(); ++Mesh) {
		if (Mesh) {
			read_lock<mesh> Lock(Mesh->Mesh);
			Mesh->Binding.Build(*Lock.GetObject(), field_70);
		}
	}
	return true;
}

// Near (inline budget): the original calls the vector3, quaternion and matrix3 constructors of both transform() where the first two are expanded here.
bool skeleton::Attach(controller &Controller, skeleton *Other, uint32 OtherBone, uint32 OwnBone, uint32 Keep, uint32 Unused)
{
	bool Circle = false;
	for (skeleton *Each = Other; Each && !Circle; Each = Each->field_74) {
		if (Each == this) {
			Circle = true;
		}
	}
	if (!Circle) {
		bone *Parent = Other->GetBone(OtherBone);
		transform Offset;
		GetBone(RootIndex)->Current = transform();
		Offset = GetBone(OwnBone)->GetTransformFrom(GetBone(RootIndex));
		Offset.Clear(Keep);
		Offset = Inverse(Offset);
		GetBone(RootIndex)->Current = Offset;
		GetBone(RootIndex)->Parent = Parent;
		Placement = GetBone(RootIndex)->GetCurrent();
		field_74 = Other;
	}
	return field_74 == Other;
}

bool skeleton::Detach(controller &Controller)
{
	if (Bones.GetCount()) {
		if (GetBone(RootIndex)->Parent) {
			bone const *From = GetBone(RootIndex);
			bone *To = GetBone(RootIndex);
			To->Current = From->GetTransformFrom(0);
			Placement = GetBone(RootIndex)->GetCurrent();
			GetBone(RootIndex)->Parent = 0;
		}
		field_74 = 0;
	}
	return field_74 == 0;
}

void skeleton::SetPosition(vector3 const &Position)
{
	if (Bones.GetCount()) {
		GetBone(RootIndex)->Current.SetPosition(Position);
		Placement.SetPosition(Position);
	}
}

void skeleton::Update(controller &Controller, frame_scope &Scope)
{
	if (field_6c && field_78 != FrameNumber) {
		field_78 = FrameNumber;
		if (field_74) {
			field_74->Update(Controller, Scope);
		}
		for (bone *Bone = GetFirstBone(); Bone != GetEndBone(); ++Bone) {
			Bone->UpdateMatrix();
		}
	}
}

// PROVEN from the budget: two small inline functions are called among the initialisers behind Placement, else SetCount<bone> (0x168b0) and the quaternion
// constructor would be expanded here. HYPOTHESIS: which two; any two of field_5c, field_6c, field_6d, field_70, field_74 and field_78 give the same code.
inline uint32 CurrentFrame() { return FrameNumber; }

inline uint32 FrameBefore(uint32 Frame) { return Frame - 1; }

// Near: 7 of 342 bytes, the original stores Meshes.Count before field_5c.
skeleton::skeleton() : RootIndex(0), Bones(1, bone()), field_5c(0), field_6c(true), field_6d(true), field_70(this), field_74(0), field_78(FrameBefore(CurrentFrame())), field_7c(Zero), field_88(Identity)
{
}

skeleton::~skeleton()
{
}

owned_pointer<skeleton> skeleton::Copy(controller &Controller)
{
	owned_pointer<skeleton> Result(true, false, new skeleton);
	Result.GetPointer()->Bones = Bones;
	Result.GetPointer()->field_5c = field_5c;
	Result.GetPointer()->Meshes = Meshes;
	Result.GetPointer()->Relink();
	return Result;
}

void skeleton::Relink()
{
	for (uint32 Index = 0; Index < Bones.GetCount(); ++Index) {
		if (Bones[Index].Parent) {
			Bones[Index].Parent = &Bones[Bones[Index].ParentIndex];
		}
	}
	field_5c = 0;
	for (uint32 Each = 0; Each < Meshes.GetCount(); ++Each) {
		lock<mesh> Lock(Meshes[Each].Mesh);
		mesh *Mesh = Lock.GetObject();
		Meshes[Each].Binding.Build(*Mesh, this);
		field_5c += Mesh->Triangles.GetCount();
	}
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
