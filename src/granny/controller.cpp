// granny.dll 0x16de0-0x17f60: what drives the affectors of a skeleton. File, class and member names are ours.
#include "granny/controller.h"
#include "granny/skeleton.h"

bool controller::Add(owned_pointer<skeleton> &Skeleton)
{
	bool Result = false;
	Skeletons.Append(Skeleton);
	if (!Skeletons.IsEmpty()) {
		Result = true;
	}
	return Result;
}

// Near: the original calls ??_Eskeleton for the temporary of Remove, ours expands it (budget). The rest is equal.
owned_pointer<skeleton> controller::RemoveSkeleton(skeleton *Skeleton)
{
	owned_pointer<skeleton> Result;
	owner_list<owned_pointer<skeleton> >::iterator Found = Skeletons.Search(Skeleton);
	if (Found != Skeletons.End()) {
		for (owner_list<owned_pointer<skeleton> >::iterator Each = Skeletons.Begin(); Each != Skeletons.End(); ++Each) {
			(*Each).GetPointer()->Forget(*this, Skeleton);
		}
		Notify(Skeleton, 0, false);
		Result = Skeletons.Remove(Found);
	}
	return Result;
}

bool controller::AddAffector(owned_pointer<cas::animation_affector> &Affector)
{
	Affectors.Insert(Last, Affector);
	return true;
}

owned_pointer<cas::animation_affector> controller::RemoveAffector(cas::animation_affector *Affector)
{
	owned_pointer<cas::animation_affector> Result;
	owner_list<owned_pointer<cas::animation_affector> >::iterator Found = Affectors.Search(Affector);
	if (Found != Affectors.End()) {
		Result = Affectors.Remove(Found);
	}
	return Result;
}

void controller::NotifyRemoved(void *Object, bool UncontrolledOnly)
{
	Notify(Object, 1, UncontrolledOnly);
}

// Near: the original calls the destructor of the temporary of Remove instead of expanding it (budget: more is used up before it than here).
void controller::SetPriority(cas::animation_affector *Affector, real32 Priority)
{
	owned_pointer<cas::animation_affector> Moved;
	owner_list<owned_pointer<cas::animation_affector> >::iterator Place = Affectors.End();
	for (owner_list<owned_pointer<cas::animation_affector> >::iterator Each = Affectors.Begin(); Each != Affectors.End(); ) {
		owner_list<owned_pointer<cas::animation_affector> >::iterator Current = Each;
		cas::animation_affector *Other = (*Current).GetPointer();
		++Each;
		if (Other == Affector) {
			Moved = Affectors.Remove(Current);
		} else if (Other->GetPriority() > Priority && Place == Affectors.End()) {
			Place = Current;
		}
	}
	Moved.GetPointer()->SetPriority(Priority);
	Affectors.Insert(Place, Moved);
}

bool controller::SetTime(real64 NewTime)
{
	real64 From = Time;
	Time = NewTime;
	AdvanceAffectors(From);
	Refresh();
	return true;
}

bool controller::AddTime(real64 Delta)
{
	return SetTime(GetTime() + Delta);
}

void controller::Refresh()
{
	UpdateSkeletons();
}

real64 controller::GetTime() const
{
	return Time;
}

controller::controller(void *New0, void *New4) : field_0(New0), field_4(New4), Time(0), Last(0)
{
	owned_pointer<cas::animation_affector> Affector(true, false, new cas::null_affector);
	Last = Affectors.Append(Affector);
}

controller::~controller() {}

void controller::AdvanceAffectors(real64 From)
{
	for (owner_list<owned_pointer<cas::animation_affector> >::iterator Each = Affectors.Begin(); Each != Affectors.End(); ) {
		owner_list<owned_pointer<cas::animation_affector> >::iterator Current = Each;
		cas::animation_affector *Affector = (*Each).GetPointer();
		++Each;
		if (Affector->IsActive(From)) {
			Affector->Advance(From, Time);
		}
		if (!Affector->IsActive(Time) && Affector->GetUncontrolled()) {
			Affectors.Remove(Current);
		}
	}
}

void controller::UpdateSkeletons()
{
	frame_scope Scope;
	for (owner_list<owned_pointer<skeleton> >::iterator Each = Skeletons.Begin(); Each != Skeletons.End(); ++Each) {
		(*Each).GetPointer()->Update(*this, Scope);
	}
}

void controller::Notify(void *Object, int Kind, bool UncontrolledOnly)
{
	for (owner_list<owned_pointer<cas::animation_affector> >::iterator Each = Affectors.Begin(); Each != Affectors.End(); ) {
		owner_list<owned_pointer<cas::animation_affector> >::iterator Current = Each;
		cas::animation_affector *Affector = (*Each).GetPointer();
		++Each;
		if (!UncontrolledOnly || Affector->GetUncontrolled()) {
			if (Affector->IsActive(Time)) {
				Affector->HandleNotify(Object, Kind);
			}
			if (!Affector->IsActive(Time) && Affector->GetUncontrolled()) {
				Affectors.Remove(Current);
			}
		}
	}
}
