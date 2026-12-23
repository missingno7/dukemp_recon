// granny.dll 0x2f0e0-0x2f230. No original name survives; the file name is ours.
#include <windows.h>
#include "granny/system_clock.h"

void ConvertSystemTime(SYSTEMTIME const &Time, date_and_time &Result)
{
	date_and_time Converted;
	Converted.Year = Time.wYear;
	Converted.Month = (uint8)Time.wMonth;
	Converted.Day = (uint8)Time.wDay;
	Converted.DayOfWeek = (uint8)Time.wDayOfWeek;
	Converted.Hour = (uint8)Time.wHour;
	Converted.Minute = (uint8)Time.wMinute;
	Converted.Second = (uint8)Time.wSecond;
	Converted.Millisecond = Time.wMilliseconds;
	Result = Converted;
}
