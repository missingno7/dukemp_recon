// What src/granny asks of Windows: files that are only read, clocks, memory. The names belong to this module alone (port/tools/modules.py).
#include <windows.h>
#include "port.h"

// In Visual C++ 6 operator new gives 0 when there is no memory, and Granny asks for that.
void *operator new(size_t size) { return malloc(size ? size : 1); }
void operator delete(void *p) { free(p); }

BOOL QueryPerformanceFrequency(LARGE_INTEGER *per_second)
{
	per_second->QuadPart = port_counts_per_us() * (int64_t)1000000;
	return TRUE;
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *now)
{
	now->QuadPart = port_counter();
	return TRUE;
}

unsigned int timeGetTime(void) { return port_ms(); }

void Sleep(unsigned int ms)
{
	unsigned int start = port_ms();
	while (port_ms() - start < ms) {}
}

HANDLE CreateFileA(const char *name, unsigned int, unsigned int, void *, unsigned int, unsigned int, HANDLE)
{
	FILE *file = fopen(name, "rb");
	return file ? (HANDLE)file : INVALID_HANDLE_VALUE;
}

BOOL ReadFile(HANDLE file, void *to, unsigned int size, DWORD *read, void *)
{
	*read = (DWORD)fread(to, 1, size, (FILE *)file);
	return !ferror((FILE *)file);
}

DWORD SetFilePointer(HANDLE file, int position, int *, unsigned int from)
{
	return fseek((FILE *)file, position, from == FILE_CURRENT ? SEEK_CUR : SEEK_SET) ? 0xffffffff : (DWORD)ftell((FILE *)file);
}

BOOL CloseHandle(HANDLE file) { return !fclose((FILE *)file); }

static void convert_time(SYSTEMTIME *to, const struct tm *t)
{
	to->wYear = (unsigned short)(t->tm_year + 1900);
	to->wMonth = (unsigned short)(t->tm_mon + 1);
	to->wDayOfWeek = (unsigned short)t->tm_wday;
	to->wDay = (unsigned short)t->tm_mday;
	to->wHour = (unsigned short)t->tm_hour;
	to->wMinute = (unsigned short)t->tm_min;
	to->wSecond = (unsigned short)t->tm_sec;
	to->wMilliseconds = 0;
}

void GetLocalTime(SYSTEMTIME *to)
{
	time_t now = time(0);
	convert_time(to, localtime(&now));
}

void GetSystemTime(SYSTEMTIME *to)
{
	time_t now = time(0);
	convert_time(to, gmtime(&now));
}
