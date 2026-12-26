// Clock, computer, locks. See port.h.
#include <SDL3/SDL.h>
#ifdef __APPLE__
#include <malloc/malloc.h>
#define malloc_usable_size malloc_size
#else
#include <malloc.h>
#endif
#include "port.h"

Uint64 hidden_ns;          // sdl_window.cpp
Uint64 frames;
float sync_rate;           // of the screen while the frames wait for it, else 0

// Tests: every frame lasts that many microseconds, whatever the computer needs for it
Uint64 fixed_step()
{
	static const char *s = SDL_getenv("DUKEMP_STEP");
	static const Uint64 step = s ? SDL_strtoull(s, 0, 10) : 0;
	return step;
}

// Tests: so many seconds have already passed when the program starts
static Uint64 clock_start()
{
	static const char *s = SDL_getenv("DUKEMP_CLOCK");
	static const Uint64 start = s ? SDL_strtoull(s, 0, 10) * 1000000 : 0;
	return start;
}

unsigned long long port_us()
{
	Uint64 step = fixed_step();
	return clock_start() + (step ? 1000000 + frames * step : (SDL_GetTicksNS() - hidden_ns) / 1000);
}

unsigned int port_ms() { return (unsigned int)(port_us() / 1000); }

// The screen shows the frames at even distances, but the program gets to see the clock a little earlier or later each time. While the time since the
// last frame is nearly a whole number of periods of the screen, it counts as exactly that, and a tenth of the difference is made up for in each frame,
// so the sum stays right. A few frames that do not fit among many that do were only seen late; until enough fit, the clock itself counts.
unsigned long long port_frame_us()
{
	static double shown;
	static int good;
	double now = (double)port_us();
	double period = sync_rate > 0.0f && !fixed_step() ? 1e6 / sync_rate : 0.0;
	double n = period > 0.0 ? SDL_round((now - shown) / period) : 0.0;
	if (n <= 4.0 && n >= 1.0 && SDL_fabs(now - shown - n * period) < 0.25 * period)
		good = SDL_min(good + 1, 64);
	else
		good = n <= 4.0 && period > 0.0 ? SDL_max(good - 4, 0) : 0;
	n = SDL_max(n, 1.0);
	shown = good > 8 ? shown + n * period + 0.1 * (now - shown - n * period) : SDL_max(now, shown);
	return (unsigned long long)shown;
}

unsigned long long port_counter() { return SDL_GetPerformanceCounter(); }
unsigned int port_counts_per_us() { return (unsigned int)SDL_max(SDL_GetPerformanceFrequency() / 1000000, 1); }
const char *port_platform() { return SDL_GetPlatform(); }
// DUKEMP_RAM_MB: the checks play a machine with little memory
int port_ram_mb()
{
	const char *mb = SDL_getenv("DUKEMP_RAM_MB");
	int n = mb ? SDL_atoi(mb) : SDL_GetSystemRAM();
	return n > 0 ? n : 1024;  // SDL does not know it on every system
}

size_t port_block_size(void *p)
{
#ifdef _WIN32
	return _msize(p);
#else
	return malloc_usable_size(p);
#endif
}

// The lock of an archive, src/prism3d/vfs_zip.cpp; declared in port/include/windows.h
struct CRITICAL_SECTION { void *mutex; };
void InitializeCriticalSection(CRITICAL_SECTION *s) { s->mutex = SDL_CreateMutex(); }
void DeleteCriticalSection(CRITICAL_SECTION *s) { SDL_DestroyMutex((SDL_Mutex *)s->mutex); }
void EnterCriticalSection(CRITICAL_SECTION *s) { SDL_LockMutex((SDL_Mutex *)s->mutex); }
void LeaveCriticalSection(CRITICAL_SECTION *s) { SDL_UnlockMutex((SDL_Mutex *)s->mutex); }
