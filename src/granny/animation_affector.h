// cas::animation_affector and its derived classes. Class names: RTTI. Member and method names are ours.
#ifndef GRANNY_ANIMATION_AFFECTOR_H
#define GRANNY_ANIMATION_AFFECTOR_H
#include "granny/granny_types.h"

namespace cas {

class rst_state;

class animation_affector {                                       // 0x60 bytes, vtable 0x5f684
public:
	animation_affector();                                        // 0x1d920
	virtual ~animation_affector();
	virtual real64 GetDuration() = 0;
	virtual void Affect(real64 From, real64 To, real64 LocalTime, real32 Weight) = 0;
	virtual void Notify(void *Object, int Kind) = 0;

	bool IsActive(real64 Time);
	void SetActive(bool NewActive);
	bool GetUncontrolled();
	void SetUncontrolled(bool NewUncontrolled);
	real32 GetPriority();
	void SetPriority(real32 NewPriority);
	void SetStartTime(real64 NewStartTime);
	real64 GetStartTime();
	real64 GetSpeed();
	real64 GetLoopCount();
	real64 GetTotalDuration();
	real64 GetEndTime();
	void SetSpeed(real64 NewSpeed);
	void SetLoopCount(real64 NewLoopCount);
	void SetEndTime(real64 NewEndTime);
	real64 GetLastTime();
	real32 GetStartWeight();
	real32 GetWeight();
	real32 GetEndWeight();
	void SetStartWeight(real32 NewWeight);
	void SetWeight(real32 NewWeight);
	void SetEndWeight(real32 NewWeight);
	real64 GetEaseIn();
	real64 GetEaseOut();
	void SetEaseIn(real64 NewEaseIn);
	void SetEaseOut(real64 NewEaseOut);
	void Advance(real64 From, real64 To);
	void HandleNotify(void *Object, int Kind);

protected:
	void ToLocalTime(real64 Duration, real64 &Time);
	void ToLoopedTime(real64 Duration, real64 &Time);
	void ToLoopedInterval(real64 Duration, real64 &From, real64 &To);
	real64 Interpolate(real64 T0, real64 T1, real64 T, real64 V0, real64 V1);
	real32 WeightAt(real64 Time);

	bool Active;                                                 // 0x08 (the class is 8-aligned because of its real64 members)
	real32 Priority;                                             // 0x0c
	bool Uncontrolled;                                           // 0x10
	real64 StartTime;                                            // 0x18
	real64 Speed;                                                // 0x20
	real64 LoopCount;                                            // 0x28
	real64 LastLocalTime;                                        // 0x30
	real32 StartWeight, Weight, EndWeight;                       // 0x38
	real64 EaseIn, EaseOut;                                      // 0x48
	uint32 field_58;                                             // 0x58, starts as 0x1ff
};

class null_affector : public animation_affector {                // 0x68 bytes, vtable 0x5f6c8
public:
	null_affector();
	~null_affector();
	real64 GetDuration();
	void Affect(real64 From, real64 To, real64 LocalTime, real32 Weight);
	void Notify(void *Object, int Kind);

private:
	real64 Duration;                                             // 0x60
};

}
#endif
