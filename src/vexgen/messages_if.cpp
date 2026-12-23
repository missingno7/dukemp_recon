// Interface table: pointers to functions of the host executable. File and function name: pmd.dll debug information.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_message.h"

extern "C" { int (*message_history_count)(); }
extern "C" { char *(*message_history)(int); }
extern "C" { void (*verbose)(const char *, ...); }
extern "C" { void (*message)(const char *, ...); }
extern "C" { void (*warning)(const char *, ...); }
extern "C" { void (*error)(const char *, ...); }
extern "C" { void (*verbose_proc)(const char *); }
extern "C" { void (*message_proc)(const char *); }
extern "C" { void (*warning_proc)(const char *); }
extern "C" { void (*error_proc)(const char *); }
extern "C" { void (*v_assert_fail)(const char *, const char *, unsigned int, const char *); }
extern "C" { void (*strace)(const char *, ...); }
extern "C" { const char *(*v_strerror)(int); }
extern "C" { int *(*v_errno_addr)(); }

void messages_if_init(void *handle)
{
	message_history_count = (int (*)())GetProcAddress((HMODULE)handle, "message_history_count");
	message_history = (char *(*)(int))GetProcAddress((HMODULE)handle, "message_history");
	verbose = (void (*)(const char *, ...))GetProcAddress((HMODULE)handle, "verbose");
	message = (void (*)(const char *, ...))GetProcAddress((HMODULE)handle, "message");
	warning = (void (*)(const char *, ...))GetProcAddress((HMODULE)handle, "warning");
	error = (void (*)(const char *, ...))GetProcAddress((HMODULE)handle, "error");
	verbose_proc = (void (*)(const char *))GetProcAddress((HMODULE)handle, "verbose_proc");
	message_proc = (void (*)(const char *))GetProcAddress((HMODULE)handle, "message_proc");
	warning_proc = (void (*)(const char *))GetProcAddress((HMODULE)handle, "warning_proc");
	error_proc = (void (*)(const char *))GetProcAddress((HMODULE)handle, "error_proc");
	v_assert_fail = (void (*)(const char *, const char *, unsigned int, const char *))GetProcAddress((HMODULE)handle, "v_assert_fail");
	strace = (void (*)(const char *, ...))GetProcAddress((HMODULE)handle, "strace");
	v_strerror = (const char *(*)(int))GetProcAddress((HMODULE)handle, "v_strerror");
	v_errno_addr = (int *(*)())GetProcAddress((HMODULE)handle, "v_errno_addr");
}
