// Tests: lines from and to port/tests/play.py. See port.h.
#include <SDL3/SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"

void (*port_ask)(const char *what);
static char *notes;
static size_t used, room;

bool port_talking()
{
	static const bool on = SDL_getenv("DUKEMP_TALK") != 0;
	return on;
}

bool port_talk_read(char *line, int size)
{
	fflush(stdout);
	if (!fgets(line, size, stdin))
		return false;
	line[strcspn(line, "\r\n")] = 0;
	return true;
}

void port_say(const char *format, ...)
{
	char text[1024];
	va_list args;
	va_start(args, format);
	SDL_vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	fputc('>', stdout);  // the program prints other things as well
	fputs(text, stdout);
	fputc('\n', stdout);
}

void port_note(const char *format, ...)
{
	char text[1024];
	va_list args;
	if (!port_talking())
		return;
	va_start(args, format);
	SDL_vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	size_t n = strlen(text);
	if (used + n + 3 > room) {
		room = room * 2 + n + 65536;
		notes = (char *)realloc(notes, room);
	}
	notes[used++] = '>';
	memcpy(notes + used, text, n);
	used += n;
	notes[used++] = '\n';
}

void port_say_notes()
{
	fwrite(notes, 1, used, stdout);
	used = 0;
}
