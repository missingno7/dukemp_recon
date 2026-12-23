// Message channels and the message history of the console (0x1260-0x1765). The log file is in log.cpp.
// Exported names: export table. All other names are inferred.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/prism3d.h"
#include "p3/p3_system.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>

typedef void (*message_hook_t)(const char *);

#define MSG_SIZE 0x2800

void log_printf(const char *fmt, ...);  // log.cpp

P3_EXPORT void rend_line()
{
}

#define HISTORY_SIZE 100000
#define HISTORY_LINES 1000

static int history_cur;
static int history_first;
static char *line_ptrs[HISTORY_LINES];
static char *history_buf;
static char *history_ptr;

void progress_show(float part);
void progress_spin();

static struct {
	message_hook_t warning;
	message_hook_t message;
	message_hook_t verbose;
	message_hook_t error;
	void (*progress)(float);
	void (*spin)();
} hooks = {
	(message_hook_t)rend_line, (message_hook_t)rend_line, (message_hook_t)rend_line, (message_hook_t)rend_line,
	progress_show, progress_spin
};

void message_reset_hooks();

void message_init()
{
	history_first = 0;
	history_cur = 0;
	history_buf = (char *)malloc(HISTORY_SIZE);
	history_ptr = history_buf;
	memset(line_ptrs, 0, sizeof(line_ptrs));
	message_reset_hooks();
}

void message_reset_hooks()
{
	hooks.error = hooks.verbose = hooks.message = hooks.warning = (message_hook_t)rend_line;
}

void message_shutdown()
{
	free(history_buf);
}

// Colour codes are a backslash and a letter.
void strip_colors(char *d, const char *s)
{
	while (*s) {
		if (*s == '\\' && s[1] != '\\')
			s += 2;
		else
			*d++ = *s++;
	}
	*d = 0;
}

P3_EXPORT const char *message_history(int i)
{
	return line_ptrs[(history_cur - i + HISTORY_LINES - 1) % HISTORY_LINES];
}

P3_EXPORT int message_history_count()
{
	if (history_first <= history_cur)
		return history_cur - history_first;
	return history_cur - history_first + HISTORY_LINES;
}

void history_add(const char *s)
{
	int len;

	if (!history_ptr)
		return;
	len = strlen(s) + 1;
	if (history_ptr + len > history_buf + HISTORY_SIZE) {
		while (line_ptrs[history_first] >= history_ptr) {
			line_ptrs[history_first] = 0;
			history_first = (history_first + 1) % HISTORY_LINES;
		}
		history_ptr = history_buf;
	}
	while (line_ptrs[history_first] && line_ptrs[history_first] >= history_ptr && line_ptrs[history_first] < history_ptr + len) {
		line_ptrs[history_first] = 0;
		history_first++;
	}
	strcpy(history_ptr, s);
	line_ptrs[history_cur] = history_ptr;
	history_ptr += len;
	history_cur = (history_cur + 1) % HISTORY_LINES;
	line_ptrs[history_cur] = 0;
}

P3_EXPORT void verbose_proc(const char *s)
{
	history_add(s);
	if (hooks.verbose)
		hooks.verbose(s);
}

P3_EXPORT void message_proc(const char *s)
{
	char buf[MSG_SIZE];

	history_add(s);
	if (hooks.message)
		hooks.message(s);
	strip_colors(buf, s);
	log_printf(buf);
}

P3_EXPORT void warning_proc(const char *s)
{
	char buf[MSG_SIZE];

	history_add(s);
	if (hooks.warning)
		hooks.warning(s);
	strip_colors(buf, s);
	log_printf(buf);
}

P3_EXPORT void error_proc(const char *s)
{
	char buf[MSG_SIZE];

	history_add(s);
	if (hooks.error)
		hooks.error(s);
	strip_colors(buf, s);
	log_printf(buf);
}

#define ERROR_PREFIX "\\r*** ERROR *** "
#define WARNING_PREFIX "\\y*** WARN *** "

P3_EXPORT void error(const char *fmt, ...)
{
	char buf[MSG_SIZE];
	va_list ap;

	strcpy(buf, ERROR_PREFIX);
	va_start(ap, fmt);
	if ((unsigned int)v_vsnprintf(buf + sizeof(ERROR_PREFIX) - 1, sizeof(buf) - sizeof(ERROR_PREFIX) - 3, fmt, ap) >= sizeof(buf) - sizeof(ERROR_PREFIX) - 3)
		buf[sizeof(buf) - 5] = 0;
	va_end(ap);
	error_proc(buf);
}

P3_EXPORT void warning(const char *fmt, ...)
{
	char buf[MSG_SIZE];
	va_list ap;

	strcpy(buf, WARNING_PREFIX);
	va_start(ap, fmt);
	if ((unsigned int)v_vsnprintf(buf + sizeof(WARNING_PREFIX) - 1, sizeof(buf) - sizeof(WARNING_PREFIX) - 3, fmt, ap) >= sizeof(buf) - sizeof(WARNING_PREFIX) - 3)
		buf[sizeof(buf) - 5] = 0;
	va_end(ap);
	warning_proc(buf);
}

P3_EXPORT void message(const char *fmt, ...)
{
	char buf[MSG_SIZE];
	va_list ap;

	va_start(ap, fmt);
	if ((unsigned int)v_vsnprintf(buf, sizeof(buf) - 2, fmt, ap) >= sizeof(buf) - 2)
		buf[sizeof(buf) - 3] = 0;
	va_end(ap);
	message_proc(buf);
}

P3_EXPORT void verbose(const char *fmt, ...)
{
	char buf[MSG_SIZE];
	va_list ap;

	va_start(ap, fmt);
	if ((unsigned int)v_vsnprintf(buf, sizeof(buf) - 2, fmt, ap) >= sizeof(buf) - 2)
		buf[sizeof(buf) - 3] = 0;
	va_end(ap);
	verbose_proc(buf);
}

static char spinner_chars[] = "-\\|/";

void progress_show(float part)
{
	printf("> %.3f%%\r", part * 100.0f);
	fflush(stdout);
}

void progress_spin()
{
	static int pos;

	printf("> %c\r", spinner_chars[pos++]);
	pos &= 3;
	fflush(stdout);
}

P3_EXPORT const char *v_strerror(int e)
{
	return strerror(e);
}

P3_EXPORT int *v_errno_addr()
{
	return &errno;
}
