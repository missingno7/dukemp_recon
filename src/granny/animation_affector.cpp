// granny.dll 0x1d360-0x1db70: cas::animation_affector, base class of everything that moves a sequence (null, ik, rst, pose affector).
// The file name is inferred from the class (RTTI .?AVanimation_affector@cas@@); method names are ours.
#include <math.h>
#include "granny/animation_affector.h"
#include "granny/geometry_constants.h"

namespace cas {

bool animation_affector::IsActive(real64 Time) { return Active && GetEndTime() > Time; }

void animation_affector::SetActive(bool NewActive) { Active = NewActive; }

bool animation_affector::GetUncontrolled() { return Uncontrolled; }

void animation_affector::SetUncontrolled(bool NewUncontrolled) { Uncontrolled = NewUncontrolled; }

real32 animation_affector::GetPriority() { return Priority; }

void animation_affector::SetPriority(real32 NewPriority) { Priority = NewPriority; }

void animation_affector::SetStartTime(real64 NewStartTime) { StartTime = NewStartTime; }

real64 animation_affector::GetStartTime() { return StartTime; }

real64 animation_affector::GetSpeed() { return Speed; }

real64 animation_affector::GetLoopCount() { return LoopCount; }

real64 animation_affector::GetTotalDuration() { return GetDuration() / GetSpeed() * GetLoopCount(); }

real64 animation_affector::GetEndTime() { return GetStartTime() + GetTotalDuration(); }

void animation_affector::SetSpeed(real64 NewSpeed) { Speed = NewSpeed; }

void animation_affector::SetLoopCount(real64 NewLoopCount) { LoopCount = NewLoopCount; }

void animation_affector::SetEndTime(real64 NewEndTime) 
{
	real64 Shift = NewEndTime;
	Shift -= GetEndTime();
	StartTime = Shift + GetStartTime();
}

real64 animation_affector::GetLastTime() { return GetStartTime() + LastLocalTime / GetSpeed(); }

real32 animation_affector::GetStartWeight() { return StartWeight; }

real32 animation_affector::GetWeight() { return Weight; }

real32 animation_affector::GetEndWeight() { return EndWeight; }

void animation_affector::SetStartWeight(real32 NewWeight) { StartWeight = NewWeight; }

void animation_affector::SetWeight(real32 NewWeight) { Weight = NewWeight; }

void animation_affector::SetEndWeight(real32 NewWeight) { EndWeight = NewWeight; }

real64 animation_affector::GetEaseIn() { return EaseIn; }

real64 animation_affector::GetEaseOut() { return EaseOut; }

void animation_affector::SetEaseIn(real64 NewEaseIn) { EaseIn = NewEaseIn; }

void animation_affector::SetEaseOut(real64 NewEaseOut) { EaseOut = NewEaseOut; }

void animation_affector::Advance(real64 From, real64 To)
{
	if (Active) {
		real64 Duration = GetDuration();
		real64 LocalFrom = From;
		real64 LocalTo = To;
		real64 LocalTime = From;
		ToLoopedTime(Duration, LocalTime);
		ToLoopedInterval(Duration, LocalFrom, LocalTo);
		if (LocalTime > Duration)
			LocalTime = Duration;
		if (GetSpeed() > 0.0001)
			LastLocalTime = LocalTime;
		else
			LocalTime = LastLocalTime;
		Affect(LocalFrom, LocalTo, LocalTime, WeightAt(To));
	}
}

void animation_affector::HandleNotify(void *Object, int Kind)
{
	if (Active)
		Notify(Object, Kind);
}

animation_affector::~animation_affector() {}

animation_affector::animation_affector()
	: Active(true), Priority(0.0f), Uncontrolled(true), StartTime(0.0), Speed(1.0), LoopCount(1.0), LastLocalTime(0.0),
	  StartWeight(0.0f), Weight(1.0f), EndWeight(0.0f), EaseIn(0.0), EaseOut(0.0), field_58(0x1ff)
{
}

void animation_affector::ToLocalTime(real64 Duration, real64 &Time) { Time = (Time - GetStartTime()) * Speed; }

void animation_affector::ToLoopedTime(real64 Duration, real64 &Time)
{
	ToLocalTime(Duration, Time);
	if (LoopCount != 1.0 && Time / Duration < LoopCount) {
		real64 T = Time;
		Time = fmod(T, Duration);
	}
}

void animation_affector::ToLoopedInterval(real64 Duration, real64 &From, real64 &To)
{
	real64 Length = To - From;
	ToLoopedTime(Duration, From);
	To = From + Length * Speed;
}

real64 animation_affector::Interpolate(real64 T0, real64 T1, real64 T, real64 V0, real64 V1)
{
	return (T - T0) / (T1 - T0) * (V1 - V0) + V0;
}

real32 animation_affector::WeightAt(real64 Time)
{
	real64 Duration = GetTotalDuration();
	real64 EaseInEnd = EaseIn;
	real64 EaseOutStart = Duration - EaseOut;
	real64 T = Time - GetStartTime();
	real32 Result;
	if (T < 0.0)
		Result = StartWeight;
	else if (T < EaseInEnd)
		Result = Interpolate(0.0, EaseInEnd, T, StartWeight, Weight);
	else if (T < EaseOutStart)
		Result = Weight;
	else if (T < Duration)
		Result = Interpolate(EaseOutStart, Duration, T, Weight, EndWeight);
	else
		Result = EndWeight;
	return Result;
}

}
