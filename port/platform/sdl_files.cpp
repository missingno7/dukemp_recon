// Files: the folder of the game and the folder where the port writes. See port.h.
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

static char data_dir[1024];

void port_set_data(const char *dir)
{
	SDL_strlcpy(data_dir, dir, sizeof(data_dir));
	size_t n = strlen(data_dir);
	if (n && data_dir[n - 1] != '/' && data_dir[n - 1] != '\\')
		SDL_strlcat(data_dir, "/", sizeof(data_dir));
}

#ifdef __ANDROID__
// SDL takes relative names from the internal storage of the app, the C library from the current folder.
#include <unistd.h>
static const char *full(const char *path)
{
	static char buf[2048];
	if (*path == '/' || !getcwd(buf, 1024))
		return path;
	SDL_strlcat(buf, "/", sizeof(buf));
	SDL_strlcat(buf, path, sizeof(buf));
	return buf;
}
#else
static const char *full(const char *path) { return path; }
#endif

static bool exists(const char *path) { return SDL_GetPathInfo(full(path), 0); }

#ifndef _WIN32
// The names in the scripts of the game do not keep to upper and lower case. Corrects path, part by part, from start on.
struct search_t { const char *name; char found[256]; };

static SDL_EnumerationResult SDLCALL compare(void *user, const char *, const char *name)
{
	search_t *s = (search_t *)user;
	if (SDL_strcasecmp(s->name, name))
		return SDL_ENUM_CONTINUE;
	SDL_strlcpy(s->found, name, sizeof(s->found));
	return SDL_ENUM_SUCCESS;
}

static bool find(char *path, size_t start)
{
	for (char *p = path; *p; p++)
		if (*p == '\\')
			*p = '/';
	if (exists(path))
		return true;
	for (char *part = path + start; *part;) {
		char *end = strchr(part, '/');
		if (end)
			*end = 0;
		if (*part && !exists(path)) {
			search_t s = { part, "" };
			char c = *part;
			*part = 0;
			SDL_EnumerateDirectory(full(*path ? path : "./"), compare, &s);
			*part = c;
			if (strlen(s.found) != strlen(part)) {
				if (end)
					*end = '/';
				return false;
			}
			memcpy(part, s.found, strlen(part));
		}
		if (!end)
			break;
		*end = '/';
		part = end + 1;
	}
	return exists(path);
}
#else
static bool find(char *path, size_t) { return exists(path); }
#endif

static bool absolute(const char *name) { return *name == '/' || *name == '\\' || (*name && name[1] == ':'); }

const char *port_path(char *buf, size_t size, const char *name, int use)
{
	if (absolute(name))
		return name;
	SDL_strlcpy(buf, name, size);
	if (find(buf, 0))
		return buf;
	char other[1024];
	SDL_snprintf(other, sizeof(other), "%s%s", data_dir, name);
	bool in_data = *data_dir && find(other, strlen(data_dir));
	if (use == PORT_READ) {
		if (!in_data)
			return name;
		SDL_strlcpy(buf, other, size);
		return buf;
	}
	// A folder that only the data have is made in the other place, so that the file can be written.
	SDL_strlcpy(buf, name, size);
	for (char *p = buf; *p; p++)
		if (*p == '\\')
			*p = '/';
	char *slash = strrchr(buf, '/');
	if (slash && *data_dir) {
		*slash = 0;
		SDL_snprintf(other, sizeof(other), "%s%s", data_dir, buf);
		if (!exists(buf) && find(other, strlen(data_dir)))
			SDL_CreateDirectory(full(buf));
		*slash = '/';
	}
	if (use == PORT_CHANGE && in_data) {
		SDL_snprintf(other, sizeof(other), "%s%s", data_dir, name);
		find(other, strlen(data_dir));
		SDL_CopyFile(other, full(buf));
	}
	return buf;
}

struct list_t { char **names; int count; };

static SDL_EnumerationResult SDLCALL add(void *user, const char *, const char *name)
{
	list_t *l = (list_t *)user;
	for (int i = 0; i < l->count; i++)
		if (!SDL_strcasecmp(l->names[i], name))
			return SDL_ENUM_CONTINUE;
	l->names = (char **)SDL_realloc(l->names, (l->count + 1) * sizeof(char *));
	l->names[l->count++] = SDL_strdup(name);
	return SDL_ENUM_CONTINUE;
}

static int SDLCALL order(const void *a, const void *b) { return SDL_strcasecmp(*(char *const *)a, *(char *const *)b); }

bool port_list(const char *dir, void (*each)(void *user, const char *name), void *user)
{
	list_t l = { 0, 0 };
	char path[1024];
	bool found = false;
	SDL_strlcpy(path, dir, sizeof(path));
	if (find(path, 0))
		found = SDL_EnumerateDirectory(full(path), add, &l);
	if (*data_dir && !absolute(dir)) {
		SDL_snprintf(path, sizeof(path), "%s%s", data_dir, dir);
		if (find(path, strlen(data_dir)))
			found |= SDL_EnumerateDirectory(path, add, &l);
	}
	SDL_qsort(l.names, l.count, sizeof(char *), order);  // FindFirstFile on NTFS gives them in this order
	for (int i = 0; i < l.count; i++) {
		each(user, l.names[i]);
		SDL_free(l.names[i]);
	}
	SDL_free(l.names);
	return found;
}
