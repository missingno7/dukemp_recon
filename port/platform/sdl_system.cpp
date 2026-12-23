// Clock, computer, locks. See port.h.
#include <SDL3/SDL.h>
#include <malloc.h>
#include "port.h"

Uint64 hidden_ms;  // sdl_window.cpp
unsigned int port_ms() { return (unsigned int)(SDL_GetTicks() - hidden_ms); }
unsigned long long port_counter() { return SDL_GetPerformanceCounter(); }
unsigned int port_counts_per_us() { return (unsigned int)SDL_max(SDL_GetPerformanceFrequency() / 1000000, 1); }
const char *port_platform() { return SDL_GetPlatform(); }
int port_ram_mb() { return SDL_GetSystemRAM(); }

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
