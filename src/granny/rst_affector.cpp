// granny.dll 0x2d820-0x2dd00, class cas::rst_affector. Method names are ours.
#include "granny/rst_affector.h"

namespace cas {

real64 rst_affector::GetDuration() { return Duration; }

// Not equal yet: the original calls matrix3(identity_tag) inside transform(), ours expands it. Probably more inline accessors behind it.
void rst_affector::Affect(real64 From, real64 To, real64 LocalTime, real32 Weight)
{
	if (Object->field_6c) {
		lock<rst_controller> Lock(Controller);
		rst_controller *Source = Lock.GetObject();
		Source->ApplyBones(Binding, LocalTime, Weight);
		bool Relative = Object->field_6d;
		transform Motion;
		if (Relative ? Source->GetMotion(From, To, Motion, true) : Source->GetPlacement(LocalTime, Motion, true)) {
			bone *Root = Object->GetBone(Object->RootIndex);
			if (!Relative) {
				Root->Current = Object->Placement;
			}
			Motion.Multiply(Root->Current);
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

// Not equal yet: the original copies the duration with fld/fstp (44 of 208 bytes differ).
// Tried: direct members, locals, a const reference getter, a non-const getter, a setter, no local pointer.
rst_affector::rst_affector(reference<rst_controller> const &Controller_, uint32 Field64, skeleton &From, skeleton &To, skeleton *Object_)
	: Controller(Controller_), field_64(Field64), Object(Object_)
{
	lock<rst_controller> Lock(Controller);
	rst_controller *Source = Lock.GetObject();
	uint32 Count = Source->GetBoneCount();
	Binding.Build(From, To, *Object, Count, Source->GetBoneNames());
	Duration = Source->GetDuration();
}

rst_affector::~rst_affector() {}

}
