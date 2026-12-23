// Log file (0x1000-0x1250). A source file of its own: its variables stand in front of its strings, and those of messages.cpp behind them
// (.data 0x3c130-0x3c19b and 0x3c19c, .bss 0x74ab0-0x74bb7 and 0x74bb8). File name: ours.
// Exported names: export table. All other names are inferred.
#include "prism3d/prism3d.h"
#include "p3/p3_system.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>

typedef void (*message_hook_t)(const char *);

P3_EXPORT void rend_line();  // the empty function: the linker folded several of them

#define MSG_SIZE 0x2800

static char log_name[256];
static FILE *log_file;
static message_hook_t log_hook = (message_hook_t)rend_line;
static bool log_enabled = true;

// Opens the log file: once with a name, later without.
bool log_open(const char *name, bool truncate)
{
	time_t t;

	strcpy(log_name, name);
	if (name) {
		if (truncate)
			log_file = fopen(name, "wt");
		else
			log_file = fopen(name, "a+");
	}
	if (log_file) {
		time(&t);
		fprintf(log_file, "******** : prism3d.log created on : %s", ctime(&t));
	}
	return true;
}

void log_close()
{
	if (log_file) {
		fclose(log_file);
		log_file = 0;
	}
}

void log_write(const char *s)
{
	time_t t;
	struct tm now;
	char buf[MSG_SIZE];
	int n;

	time(&t);
	now = *localtime(&t);
	n = strftime(buf, sizeof(buf), "%X : ", &now);
	v_snprintf0(buf + n, sizeof(buf) - n, s);
	if (log_enabled && log_name[0] && log_file) {
		fputs(buf, log_file);
		fputs("\n", log_file);
		fflush(log_file);
	}
	fputs(buf, stdout);
	fputc('\n', stdout);
	if (log_hook)
		log_hook(buf);
}

void log_printf(const char *fmt, ...)
{
	char buf[MSG_SIZE];
	va_list ap;

	va_start(ap, fmt);
	if ((unsigned int)v_vsnprintf(buf, sizeof(buf), fmt, ap) >= sizeof(buf))
		buf[sizeof(buf) - 1] = 0;
	va_end(ap);
	log_write(buf);
}

void log_enable(bool on)
{
	log_enabled = on;
}

P3_EXPORT void v_assert_fail(const char *expr, const char *file, int line, const char *func)
{
	strace("%s:%d: %s: Assertion `%s' failed.", file, line, func, expr);
	abort();
}

P3_EXPORT void strace(const char *fmt, ...)
{
	char buf[MSG_SIZE];
	va_list ap;

	va_start(ap, fmt);
	v_vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	log_printf("%s", buf);
}
