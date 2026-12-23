// Command line (0x1a440-0x1a55f). A source file of its own: its five variables (.bss 0x98340-0x98d4b) stand in front of the five of cmd.cpp (0x98d50),
// which a single file would mix by the hash of the names. File name: ours, after the prefix of the functions.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/cmd.h"
#include "p3/p3_system.h"
#include <string.h>

#define MAX_CDL_ARGS 128

static int cdl_cur;
static int cdl_end;
static char command_line[0x800];
static char *args[MAX_CDL_ARGS];
static int cdl_args_count;

void cdl_init(int argc, char **argv)
{
	char *d = command_line;

	for (int i = 0; i < argc; i++) {
		args[i] = d;
		d = v_stpcpy(d, argv[i]) + 1;
	}
	cdl_args_count = argc;
}

// Finds a switch; its arguments reach up to the next word that starts with a minus.
P3_EXPORT int cdl_param(const char *name, int start)
{
	for (cdl_cur = start; cdl_cur < cdl_args_count; cdl_cur++)
		if (!strcmp(name, args[cdl_cur]))
			break;
	if (cdl_cur == cdl_args_count)
		return -1;
	for (cdl_end = cdl_cur + 1; cdl_end < cdl_args_count; cdl_end++)
		if (args[cdl_end][0] == '-')
			break;
	return cdl_cur;
}

P3_EXPORT int cdl_argc()
{
	return cdl_end - cdl_cur;
}

P3_EXPORT const char *cdl_argv(int i)
{
	return args[cdl_cur + i];
}
