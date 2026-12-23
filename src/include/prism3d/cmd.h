#ifndef PRISM3D_CMD_H
#define PRISM3D_CMD_H
// Console: commands, variables, key bindings, command line. Function names: export table; type, member and other names: inferred.
#include "prism3d/prism3d.h"
#include "p3/p3_containers.h"
#include "p3/p3_system.h"

class text_parser_t {
public:
	P3_API text_parser_t();
	P3_API ~text_parser_t();
	P3_API unsigned long finished_reading();
	P3_API unsigned long read_line(char *, unsigned long);
	P3_API void reset();
	P3_API void set_buffer(const void *, unsigned long);
private:
	unsigned long size;    // 0x0, members: p3/p3_defs.h
	const char *start, *ptr, *end;
	int line;              // 0x10
	const char *last_ptr;
	int last_line;         // 0x18
};

class cvar_t {
public:
	P3_API bool is_read_only();
	P3_API void link(cvar_t *);
	P3_API void print();
	P3_API void reset();
	P3_API bool set(const char *);
	P3_API void set_default();
	P3_API bool store(void *);
	P3_API void unlink();
	const char *get_ext_value() { return linked ? linked->get_ext_value() : ext_value; }  // name ours
	const char *get_string() { return linked ? linked->get_string() : direct ? ext_value : value; }

	char name[32];
	char def_text[64];     // 0x20
	int type;              // 0x60: 0 integer, 1 float, 2 string
	bool (*callback)(cvar_t *, const char *);  // 0x64: checks a new value
	bool archive;          // 0x68
	bool direct;           // 0x69: the text lives at ext_value
	bool unk_6a;
	int hash;              // 0x6c
	bool changed;          // 0x70
	bool shadow;           // 0x71
	char text[66];         // 0x72
	char *value;           // 0xb4
	char *ext_value;       // 0xb8
	cvar_t *linked;        // 0xbc
	cvar_t *linked_by;     // 0xc0
	cvar_t *next;          // 0xc4
	cvar_t *prev;          // 0xc8
	void *user;            // 0xcc
};

struct cmd_t {
	const char *name;
	void (*func)();
	int hash;
	cmd_t *next;
};

struct bind_t {  // size 0xa8
	bool used;
	char trigger[32];      // 0x1
	char command[128];     // 0x21
	bool always;           // 0xa1: runs also while the game does not get the keys
	bool archive;          // 0xa2: stored in the configuration file
	int unk_a4;
};

struct impulse_t;
struct trigger_t;

int name_hash(const char *s);
P3_EXPORT cvar_t *cvar_get(const char *name);
P3_EXPORT cvar_t *cvar_get_list();
P3_EXPORT void cvar_register_variable(cvar_t *v, bool shadow);
P3_EXPORT void cvar_link(cvar_t *v, cvar_t *to);
bool cvar_command(const char *line);
void cvar_store(const char *path);

P3_EXPORT bool cmd_execute(const char *line);
P3_EXPORT void cmd_execute_block(const char *text, int len);
P3_EXPORT void cmd_register_command(cmd_t *c);
P3_EXPORT void cmd_unregister_command(cmd_t *c);
P3_EXPORT void cmd_add(const char *line);
P3_EXPORT char **cmd_argv();
P3_EXPORT int cmd_argc();

P3_EXPORT int cdl_param(const char *name, int start);
P3_EXPORT int cdl_argc();
P3_EXPORT const char *cdl_argv(int i);

P3_EXPORT bool bind_del(bind_t *b);
P3_EXPORT void bind_add_cmd(const char *trigger, const char *command, bool always, bool archive);
P3_EXPORT void bind_add_imp(const char *trigger, const char *alias, int slot, bool flag);

P3_EXPORT trigger_t *inp_trigger(int code);
P3_EXPORT trigger_t *inp_trigger_name(const char *name);
P3_EXPORT trigger_t *inp_trigger_impulsealias(const char *alias, int slot, trigger_t *after);
P3_EXPORT trigger_t *inp_trigger_command(const char *command, trigger_t *after);
P3_EXPORT impulse_t *inp_impulse_getaliased(const char *alias);

#endif
