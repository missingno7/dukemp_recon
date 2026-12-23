// granny.dll 0x2eab0-0x2f0e0. The file name is ours.
#include "granny/pose.h"

bool pose::Get4() const { return field_4; }

bool pose::Find(string const &Name, uint32 &Index) const
{
	for (uint32 Bone = 0; Bone < GetCount(); ++Bone) {
		string const &BoneName = Names[Bone];
		if (BoneName.Compare(Name) == 0) {
			Index = Bone;
			return true;
		}
	}
	return false;
}

string const &pose::GetName(uint32 Index) const { return Names[Index]; }

transform &pose::GetTransform(uint32 Index) { return Transforms[Index]; }

void pose::Set4(bool NewValue) { field_4 = NewValue; }

void pose::SetName(uint32 Index, string const &Name) { Names[Index] = Name; }

void pose::SetPosition(uint32 Index, vector3 const &Position) { Transforms[Index].Position = Position; }

void pose::SetRotation(uint32 Index, quaternion const &Rotation) { Transforms[Index].Rotation = Rotation; }

void pose::SetScale(uint32 Index, matrix3 const &Scale) { Transforms[Index].Scale = Scale; }

void pose::AddReference() { ++References; }

void pose::Release()
{
	if (--References == 0)
		delete this;
}

pose::pose(uint32 Count) : References(0), field_4(true), Names(Count), Transforms(Count) {}

pose::~pose() {}

uint32 pose::GetCount() const { return Transforms.GetCount(); }

string const *pose::GetNames() const { return Names.Begin(); }
