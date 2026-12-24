// granny.dll 0x2e660-0x2eab0, class cas::pose_affector. Method names are ours.
#include "granny/pose_affector.h"

namespace cas {

real64 pose_affector::GetDuration() { return Duration; }

void pose_affector::Affect(real64 From, real64 To, real64 LocalTime, real32 Weight)
{
	if (Object->Switches.Enabled) {
		for (uint32 Index = 0; Index < Pose->GetCount(); ++Index) {
			bone *Bone = Binding.GetBone(Index);
			if (Bone) {
				transform const &Offset = Binding.GetOffset(Index);
				transform T = Pose->GetTransform(Index);
				if (Pose->Get4()) {
					T.Multiply(Bone->Rest);
				}
				T.Multiply(Offset);
				if (Weight == 1.0f) {
					Bone->Current = T;
				} else {
					Bone->Current.Blend(Weight, T);
				}
			}
		}
	}
}

void pose_affector::Notify(void *Object_, int Kind)
{
	if (Object == Object_ && Kind >= 0 && Kind <= 1) {
		SetActive(false);
	}
}

pose_affector::pose_affector(pose *Pose_, real64 Duration_, skeleton &From, skeleton &To, skeleton *Object_)
	: Pose(Pose_), Duration(Duration_), Object(Object_)
{
	Binding.Build(From, To, *Object_, Pose->GetCount(), Pose->GetNames());
	Pose->AddReference();
}

pose_affector::~pose_affector() { Pose->Release(); }

}
