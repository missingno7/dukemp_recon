// Start of the program: folders, static constructors of the two modules that the original loads before WinMain, then the engine.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#define _chdir chdir
#endif
#include "port.h"

extern "C" void port_crash_log();
void *GetProcAddress(HINSTANCE__ *module, const char *name);

int main(int argc, char **argv)
{
	port_crash_log();
	const char *data = SDL_getenv("DUKEMP_DATA"), *home = SDL_getenv("DUKEMP_HOME");
#ifdef __ANDROID__
	if (!home)
		home = SDL_GetAndroidExternalStoragePath();
#endif
	if (data)
		port_set_data(data);
	if (home && _chdir(home)) {
		SDL_Log("no folder %s", home);
		return 1;
	}
	port_open_module("p3shared");
	int (*start)(int, char **) = (int (*)(int, char **))GetProcAddress(port_open_module(""), "port_main");
	int r = start(argc, argv);
	SDL_Quit();
	return r;
}
