// Console commands of the main program (0x241e0-0x246b8). File name and all function names: ours, after the command names.
#include <sys/stat.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/spawn.h"
#include "prism3d/vfs.h"

void log_enable(bool on);

static void exec_f();
static void echo_f();
static void bind_cmd_f();
static void bind_imp_f();
static void unbind_cmd_f();
static void unbind_imp_f();
static void set_f();
static void uset_f();
static bool log_changed(cvar_t *v, const char *value);

static cmd_t exec_cmd = { "exec", exec_f };
static cmd_t echo_cmd = { "echo", echo_f };
static cmd_t bind_cmd_cmd = { "bind_cmd", bind_cmd_f };
static cmd_t bind_imp_cmd = { "bind_imp", bind_imp_f };
static cmd_t unbind_cmd_cmd = { "unbind_cmd", unbind_cmd_f };
static cmd_t unbind_imp_cmd = { "unbind_imp", unbind_imp_f };
static cmd_t set_cmd = { "set", set_f };
static cmd_t uset_cmd = { "uset", uset_f };
static cvar_t log_var = { "log", "1", 0, log_changed };

static void exec_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();
	struct _stat st;

	if (argc >= 2) {
		for (int i = 1; i < argc; i++) {
			message("<cor> executing %s", argv[i]);
			void *f = vfs_open(argv[1], 0, 0666);
			if (!f) {
				error("failed to open %s: %s", argv[i], v_strerror(v_errno()));
				return;
			}
			if (vfs_fstat(f, &st) < 0) {
				error("failed to stat  %s: %s", argv[i], v_strerror(v_errno()));
				vfs_close(f);
				return;
			}
			char *text = (char *)mem_sys_alloc(st.st_size);
			if (vfs_read(f, text, st.st_size) != st.st_size) {
				error("failed to read %s: %s", argv[i], v_strerror(v_errno()));
				vfs_close(f);
				mem_sys_free(text);
				return;
			}
			vfs_close(f);
			cmd_execute_block(text, st.st_size);
			mem_sys_free(text);
		}
	} else
		message("execute commands in files : exec filename1 [filename2 [filename3 ...]]");
}

static void bind_cmd_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();
	char trigger[256];
	char command[256];

	if (argc < 3) {
		error("bind trigger to a command : bind_cmd <trigger> <command> [privileged = 0]");
		return;
	}
	v_strncpy0(trigger, argv[1], sizeof(trigger));
	v_strncpy0(command, argv[2], sizeof(command));
	bind_add_cmd(trigger, command, (argc >= 4 ? v_atoi(argv[3]) : 0) != 0, true);
}

static void bind_imp_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();
	char trigger[256];
	char alias[256];

	if (argc < 3) {
		error("bind trigger to a impulse : bind_imp <trigger> <impulse_alias> [profile = 0]");
		return;
	}
	v_strncpy0(trigger, argv[1], sizeof(trigger));
	v_strncpy0(alias, argv[2], sizeof(alias));
	bind_add_imp(trigger, alias, argc >= 4 ? v_atoi(argv[3]) : 0, true);
}

static void unbind_cmd_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();  // not used, but the call is in the original

	if (argc < 2) {
		error("unbind commands : unbind_cmd <trigger>");
		return;
	}
	trigger_t *t = inp_trigger_name(cmd_argv()[1]);
	if (!t) {
		error("unbind_cmd: unknown trigger %s", cmd_argv()[1]);
		return;
	}
	if (t->bind)
		bind_del(t->bind);
}

static void unbind_imp_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();  // not used, but the call is in the original

	if (argc < 2) {
		error("unbind impulses : unbind_imp <trigger>");
		return;
	}
	trigger_t *t = inp_trigger_name(cmd_argv()[1]);
	if (!t) {
		error("unbind_imp: unknown trigger %s", cmd_argv()[1]);
		return;
	}
	for (int i = 0; i < 4; i++) {
		if (t->impulse[i]) {
			t->impulse[i]->refs--;
			t->impulse[i] = 0;
		}
	}
}

static void echo_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();

	if (argc > 1)
		message(argv[1]);
}

static void set_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();

	if (argc >= 2)
		spawn_set_value(argv[1], argv[2]);
}

static void uset_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();

	if (argc != 3) {
		error("uset : wrong param count");
		return;
	}
	cvar_t *v = cvar_get(argv[1]);
	if (v)
		v->set(argv[2]);
	else {
		v = (cvar_t *)mem_sys_alloc(sizeof(cvar_t));
		v->reset();
		v_strncpy0(v->name, argv[1], sizeof(v->name));
		v_strncpy0(v->def_text, argv[2], sizeof(v->def_text));
		cvar_register_variable(v, true);
	}
}

static bool log_changed(cvar_t *v, const char *value)
{
	log_enable(*value == '1');
	return true;
}

void core_register_commands()
{
	cmd_register_command(&exec_cmd);
	cmd_register_command(&echo_cmd);
	cmd_register_command(&bind_cmd_cmd);
	cmd_register_command(&bind_imp_cmd);
	cmd_register_command(&unbind_cmd_cmd);
	cmd_register_command(&unbind_imp_cmd);
	cmd_register_command(&set_cmd);
	cmd_register_command(&uset_cmd);
	cvar_register_variable(&log_var, false);
}
