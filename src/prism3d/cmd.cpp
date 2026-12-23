// Console commands. Addresses 0x1a560-0x1a935.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include "prism3d/cmd.h"
#include "p3/p3_system.h"
#include <string.h>

#define CMD_BUFFER_LINES 100
#define CMD_LINE_SIZE 128

static char cmd_buffer[CMD_BUFFER_LINES][CMD_LINE_SIZE];
static int cmd_num_args;
static char **cmd_argv_ptr;
static int cmd_pending;
static cmd_t *cmd_list;

cmd_t *cmd_find(const char *name)
{
	int hash = name_hash(name);

	for (cmd_t *c = cmd_list; c; c = c->next)
		if (c->hash == hash && !strcmp(c->name, name))
			return c;
	return 0;
}

cmd_t *cmd_get_list()
{
	return cmd_list;
}

void cmd_init()
{
	for (int i = 0; i < CMD_BUFFER_LINES; i++)
		cmd_buffer[i][0] = 0;
}

P3_EXPORT bool cmd_execute(const char *line)
{
	arg_t args;
	char echo[0x1000];
	char *p;
	cmd_t *c;

	args.separate(line, ' ', -1, true, true);
	p = echo;
	for (int i = 0; i < args.argc && p < echo + sizeof(echo); i++, p++) {
		p = v_stpncpy(p, args.argv[i], echo + sizeof(echo) - 1 - p);
		*p = ' ';
	}
	p -= echo != p;
	*p = 0;
	message(echo);
	if (args.argc == 0)
		return true;
	c = cmd_find(args.argv[0]);
	if (c) {
		cmd_num_args = args.argc;
		cmd_argv_ptr = args.argv;
		c->func();
		return true;
	}
	if (!cvar_command(line))
		error("<cmd> '%s' - unknown command", line);
	return false;
}

P3_EXPORT void cmd_execute_block(const char *text, int len)
{
	text_parser_t parser;
	char line[0x400];

	if (len < 0)
		len = strlen(text);
	parser.set_buffer(text, len);
	while (parser.read_line(line, sizeof(line)) > 0)
		cmd_execute(line);
}

P3_EXPORT void cmd_register_command(cmd_t *c)
{
	if (cmd_find(c->name))
		return;
	c->hash = name_hash(c->name);
	c->next = cmd_list;
	cmd_list = c;
}

P3_EXPORT void cmd_unregister_command(cmd_t *c)
{
	const char *name = c->name;
	int hash = name_hash(name);

	for (cmd_t **p = &cmd_list; *p; p = &(*p)->next)
		if ((*p)->hash == hash && !strcmp((*p)->name, name)) {
			*p = (*p)->next;
			return;
		}
}

P3_EXPORT void cmd_add(const char *line)
{
	int i;

	for (i = 0; i < CMD_BUFFER_LINES; i++)
		if (!cmd_buffer[i][0])
			break;
	if (i == CMD_BUFFER_LINES) {
		error("cmd_buffer_addcommand : buffer overflow !");
		return;
	}
	v_strncpy0(cmd_buffer[i], line, CMD_LINE_SIZE);
	cmd_pending++;
}

void cmd_flush()
{
	for (int i = 0; i < cmd_pending; i++) {
		cmd_execute(cmd_buffer[i]);
		cmd_buffer[i][0] = 0;
	}
	cmd_pending = 0;
}

P3_EXPORT char **cmd_argv()
{
	return cmd_argv_ptr;
}

P3_EXPORT int cmd_argc()
{
	return cmd_num_args;
}
