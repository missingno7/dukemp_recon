// Log file, message channels and the message history of the console. Addresses 0x1000-0x1765.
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

P3_EXPORT void rend_line()
{
}

#define HISTORY_SIZE 100000
#define HISTORY_LINES 1000

static int history_head;
static int history_tail;
static char *history_lines[HISTORY_LINES];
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
	history_tail = 0;
	history_head = 0;
	history_buf = (char *)malloc(HISTORY_SIZE);
	history_ptr = history_buf;
	memset(history_lines, 0, sizeof(history_lines));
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
static void strip_colors(char *d, const char *s)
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
	return history_lines[(history_head - i + HISTORY_LINES - 1) % HISTORY_LINES];
}

P3_EXPORT int message_history_count()
{
	if (history_tail <= history_head)
		return history_head - history_tail;
	return history_head - history_tail + HISTORY_LINES;
}

static void history_add(const char *s)
{
	int len;

	if (!history_ptr)
		return;
	len = strlen(s) + 1;
	if (history_ptr + len > history_buf + HISTORY_SIZE) {
		while (history_lines[history_tail] >= history_ptr) {
			history_lines[history_tail] = 0;
			history_tail = (history_tail + 1) % HISTORY_LINES;
		}
		history_ptr = history_buf;
	}
	while (history_lines[history_tail] && history_lines[history_tail] >= history_ptr && history_lines[history_tail] < history_ptr + len) {
		history_lines[history_tail] = 0;
		history_tail++;
	}
	strcpy(history_ptr, s);
	history_lines[history_head] = history_ptr;
	history_ptr += len;
	history_head = (history_head + 1) % HISTORY_LINES;
	history_lines[history_head] = 0;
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
