// granny.dll 0x2d820-0x2dd00, class cas::rst_affector. Method names are ours.
#include "granny/rst_affector.h"

namespace cas {

real64 rst_affector::GetDuration() { return Duration; }

// The number of small inline calls behind transform() decides that its matrix3(identity_tag) is called and not expanded.
void rst_affector::Affect(real64 From, real64 To, real64 LocalTime, real32 Weight)
{
	if (Object->IsEnabled()) {
		read_lock<rst_controller> Lock(Controller);
		rst_controller *Source = Lock.GetObject();
		Source->ApplyBones(Binding, LocalTime, Weight);
		bool Relative = Object->IsAccumulating();
		transform Motion;
		if (Relative ? Source->GetMotion(From, To, Motion, true) : Source->GetPlacement(LocalTime, Motion, true)) {
			bone *Root = Object->GetBone(Object->RootIndex);
			if (!Relative) {
				Root->SetCurrent(Object->GetPlacement());
			}
			Motion.Multiply(Root->GetCurrent());
			Root->Current.Blend(Weight, Motion);
		}
	}
}

void rst_affector::Notify(void *Object_, int Kind)
{
	if (Object == Object_ && Kind >= 0 && Kind <= 1) {
		SetActive(false);
	}
}

rst_affector::rst_affector(reference<rst_controller> const &Controller_, uint32 Field64, skeleton &From, skeleton &To, skeleton *Object_)
	: Controller(Controller_), field_64(Field64), Object(Object_)
{
	read_lock<rst_controller> Lock(Controller);
	rst_controller *Source = Lock.GetObject();
	uint32 Count = Source->GetBoneCount();
	Binding.Build(From, To, *Object, Count, Source->GetBoneNames());
	Duration = Source->GetDuration();
}

rst_affector::~rst_affector() {}

}
