// granny.dll 0x2f230-0x2f460: win32_system_clock. The file name is inferred from the class (RTTI).
#include <windows.h>
#include <mmsystem.h>
#include "granny/system_clock.h"

void ConvertSystemTime(SYSTEMTIME const &Time, date_and_time &Result);

real64 win32_system_clock::GetSeconds()
{
	LARGE_INTEGER Ticks;
	if (HasPerformanceCounter && QueryPerformanceCounter(&Ticks))
		return Ticks.QuadPart * SecondsPerTick;
	return timeGetTime() * SecondsPerTick;
}

void win32_system_clock::GetDateAndTime(date_and_time &Result, bool Local)
{
	SYSTEMTIME Time;
	if (Local)
		GetLocalTime(&Time);
	else
		GetSystemTime(&Time);
	ConvertSystemTime(Time, Result);
}

real64 win32_system_clock::GetSecondsPerTick() { return SecondsPerTick; }

win32_system_clock::win32_system_clock()
{
	LARGE_INTEGER Frequency;
	if (QueryPerformanceFrequency(&Frequency)) {
		HasPerformanceCounter = true;
		SecondsPerTick = 1.0 / Frequency.QuadPart;
	} else {
		HasPerformanceCounter = false;
		SecondsPerTick = 0.001;
	}
}

win32_system_clock::~win32_system_clock() {}
