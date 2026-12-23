// Start of the program: folders (on Android GameActivity sets the two variables), static constructors of the two modules that the original loads before WinMain, then the engine.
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

#ifndef __ANDROID__
static bool is_file(const char *folder, const char *name)
{
	char path[2048];
	SDL_PathInfo info;
	SDL_snprintf(path, sizeof(path), "%s%s", folder, name);
	return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE;
}

static bool is_game(const char *folder) { return is_file(folder, "prism3d.ini") && is_file(folder, "duke/base/db_cor.zipfs"); }

static bool enter(const char *folder)  // makes it the current folder, if files can be written there
{
	char path[2048];
	SDL_CreateDirectory(folder);
	SDL_snprintf(path, sizeof(path), "%s/dukemp.tmp", folder);
	SDL_IOStream *f = SDL_IOFromFile(path, "wb");
	if (!f)
		return false;
	SDL_CloseIO(f);
	SDL_RemovePath(path);
#ifdef _WIN32
	wchar_t *wide = (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", folder, SDL_strlen(folder) + 1);
	bool ok = wide && !_wchdir(wide);
	SDL_free(wide);
	return ok;
#else
	return !chdir(folder);
#endif
}

// A start without the two variables, by a double click: the game is in the folder of the program or in the one above. What the port writes stays apart from
// the settings and saved games of the original: in the folder of the program, or in one of its own when the program lies in the middle of the game.
// Where nothing can be written (Program Files) it goes to the folder that the system has for the user.
static bool find_game()
{
	const char *base = SDL_GetBasePath();
	char game[2048], own[2048];

	SDL_strlcpy(game, base ? base : "", sizeof(game));
	SDL_strlcpy(own, base ? base : "", sizeof(own));
	if (is_game(game))
		SDL_strlcat(own, "dukemp-port", sizeof(own));
	else
		SDL_strlcat(game, "../", sizeof(game));
	if (!is_game(game)) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Duke Nukem: Manhattan Project",
			"The game was not found.\n\nPut the folder with this program into the folder of the installed game, the one with prism3d.ini and the folder duke, and start it again.", 0);
		return false;
	}
	if (enter(own)) {
		port_set_data("../");  // no letters in it that the C library of Windows reads in another way than SDL
		return true;
	}
	port_set_data(game);
	char *user = SDL_GetPrefPath(0, "dukemp-port");
	bool ok = user && enter(user);
	SDL_free(user);
	return ok;
}
#endif

int main(int argc, char **argv)
{
	port_crash_log();
	const char *data = SDL_getenv("DUKEMP_DATA"), *home = SDL_getenv("DUKEMP_HOME");
	if (data)
		port_set_data(data);
#ifndef __ANDROID__
	else if (!home && !find_game())
		return 1;
#endif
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
