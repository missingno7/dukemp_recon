// system_clock and win32_system_clock. Class names: RTTI (both are outside namespace cas). Member names are ours.
#ifndef GRANNY_SYSTEM_CLOCK_H
#define GRANNY_SYSTEM_CLOCK_H
#include "granny/granny_types.h"

struct date_and_time {                                           // 12 bytes
	uint32 Year;
	uint8 Month, Day, DayOfWeek, Hour, Minute, Second;
	uint16 Millisecond;
};

class system_clock {                                             // vtable 0x60098
public:
	virtual real64 GetSeconds() = 0;
	virtual void GetDateAndTime(date_and_time &Result, bool Local) = 0;
	virtual real64 GetSecondsPerTick() = 0;
	virtual ~system_clock() {}
};

class win32_system_clock : public system_clock {                 // 0x10 bytes, vtable 0x60084
public:
	real64 GetSeconds();
	void GetDateAndTime(date_and_time &Result, bool Local);
	real64 GetSecondsPerTick();
	win32_system_clock();
	~win32_system_clock();

private:
	bool HasPerformanceCounter;                                  // 0x04
	real64 SecondsPerTick;                                       // 0x08
};

#endif
