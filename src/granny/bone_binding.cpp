// granny.dll 0x1dd10-0x1e770. File and function names are ours.
#include "granny/bone_binding.h"

transform const &bone_binding::GetOffset(uint32 Index) const { return Offsets[Index]; }

bone *bone_binding::GetBone(uint32 Index) const { return Bones[Index]; }

// The offset leads from the rest position of the bone in From to that of the bone with the same name in To.
int bone_binding::Build(skeleton &From, skeleton &To, skeleton &Object, uint32 Count, string const *Names)
{
	Offsets.Allocate(Count);
	Bones.Allocate(Count);
	for (uint32 Index = 0; Index < Count; ++Index) {
		bone *FromBone = FindBone(From, Names[Index]);
		bone *ToBone = FindBone(To, Names[Index]);
		bone *ObjectBone = FindBone(Object, Names[Index]);
		if (ObjectBone == Object.GetEndBone()) {
			ObjectBone = 0;
		}
		transform Offset;
		if (FromBone != From.GetEndBone() && ToBone != To.GetEndBone()) {
			transform const &FromRest = FromBone->GetRest();
			transform const &ToRest = ToBone->GetRest();
			Offset = Multiply(ToRest, Inverse(FromRest));
		}
		Offsets[Index] = Offset;
		Bones[Index] = ObjectBone;
	}
	return 0;
}

bone_binding::bone_binding() {}

bone_binding::~bone_binding() {}
