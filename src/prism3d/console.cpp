// Console commands that show lists and send signals (0x25ca0-0x2631e). File and function names: ours, after the commands.
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "prism3d/cmd.h"
#include "prism3d/main.h"
#include "prism3d/spawn.h"
#include "prism3d/srv.h"
#include "prism3d/vfs.h"
#include "p3/p3_containers.h"

static void ps_f();
static void maps_f();
static void cvars_f();
static void cmds_f();
static void ver_f();
static void signal_f();
static void eset_f();
static void toggle_f();
static void debug_f();

static cmd_t ps_cmd = { "ps", ps_f };
static cmd_t maps_cmd = { "maps", maps_f };
static cmd_t cvars_cmd = { "cvars", cvars_f };
static cmd_t cmds_cmd = { "cmds", cmds_f };
static cmd_t ver_cmd = { "ver", ver_f };
static cmd_t signal_cmd = { "signal", signal_f };
static cmd_t eset_cmd = { "eset", eset_f };
static cmd_t toggle_cmd = { "toggle", toggle_f };
static cmd_t debug_cmd = { "debug", debug_f };

static void debug_f()
{
}

static void ver_f()
{
	message("1.0.1 (Jun 11 2002)");
}

static void signal_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();

	if (argc == 3) {
		if (!spawn_set_pin(argv[1], (unsigned long)-1, (unsigned long)-1, v_atoi(argv[2])))
			error("<con> unable to set pin %s", argv[1]);
	} else
		error("<con> args error");
}

static void eset_f()
{
	int argc = cmd_argc();
	char **argv = cmd_argv();

	if (argc == 3) {
		if (!spawn_set_value(argv[1], argv[2]))
			error("<con> unable to set value %s", argv[1]);
	} else
		error("<con> args error");
}

static void toggle_f()
{
	unsigned int argc = cmd_argc();
	char **argv = cmd_argv();
	char buf[32];

	if (argc >= 2) {
		for (unsigned int i = 1; i < argc; i++) {
			cvar_t *v = cvar_get(argv[i]);
			if (v) {
				if (v->type == 0) {
					v_snprintf0(buf, sizeof(buf), "%d", v_atoi(v->get_string()) == 0);
					v->set(buf);
				} else
					error("<toggle> cvar (%s) non integer type", argv[0]);
			} else
				error("<toggle> cvar (%s) not found", argv[0]);
		}
	} else
		error("<toggle> need to specify cvar name");
}

static void ps_f()
{
	entity_t *e;

	spawn_search("%s", "");
	message("-- name --------------- code -------------- sid ---- uid ----- rlevel -------");
	while ((e = (entity_t *)spawn_search_get()) != 0)
		message(" %-21s %-21s %-8d %-10d %-1d", e->name, e->get_classname(), e->sid, e->uid, e->run_level);
	spawn_search_stop();
}

static int compare_names(const void *a, const void *b)
{
	return strcmp((const char *)vdatalist_t::get_data(*(vdatalist_t::node_t **)a),
		(const char *)vdatalist_t::get_data(*(vdatalist_t::node_t **)b));
}

static void maps_f()
{
	vdatalist_t list;
	bmem_manager nodes;
	char names[128];
	char path[256];
	struct _stat st;

	list.init_mm(64, 32, &nodes);
	message("--------------");
	message("available maps");
	message("--------------");
	void *f = vfs_open("maps/", 0, 0666);
	if (f) {
		memset(names, 0, sizeof(names));
		while (vfs_read(f, names, sizeof(names) - 1) > 0) {
			for (char *s = names; *s; s += strlen(s) + 1) {
				sprintf(path, "maps/%s", s);
				if (!vfs_stat(path, &st) && (st.st_mode & _S_IFMT) == _S_IFDIR && *s != '.')
					v_strncpy0((char *)vdatalist_t::get_data(list.append()), s, strlen(s) + 1);
			}
			memset(names, 0, sizeof(names));
		}
		vfs_close(f);
		list.sort(compare_names);
		for (vdatalist_t::node_t *n = list.get_first(); n; n = list.get_next(n))
			message("%s", vdatalist_t::get_data(n));
		list.remove_all();
	}
}

static void cvars_f()
{
	vdatalist_t list;
	bmem_manager nodes;

	list.init_mm(64, 32, &nodes);
	for (cvar_t *v = cvar_get_list(); v; v = v->next)
		v_strncpy0((char *)vdatalist_t::get_data(list.append()), v->name, strlen(v->name) + 1);
	list.sort(compare_names);
	message("---------------");
	message("available cvars");
	message("---------------");
	for (vdatalist_t::node_t *n = list.get_first(); n; n = list.get_next(n))
		message("%s", vdatalist_t::get_data(n));
	list.remove_all();
}

static void cmds_f()
{
	vdatalist_t list;
	bmem_manager nodes;

	list.init_mm(64, 32, &nodes);
	for (cmd_t *c = cmd_get_list(); c; c = c->next)
		v_strncpy0((char *)vdatalist_t::get_data(list.append()), c->name, strlen(c->name) + 1);
	list.sort(compare_names);
	message("------------------");
	message("available commands");
	message("------------------");
	for (vdatalist_t::node_t *n = list.get_first(); n; n = list.get_next(n))
		message("%s", vdatalist_t::get_data(n));
	list.remove_all();
}

void con_init()
{
	cmd_register_command(&ps_cmd);
	cmd_register_command(&maps_cmd);
	cmd_register_command(&cvars_cmd);
	cmd_register_command(&cmds_cmd);
	cmd_register_command(&ver_cmd);
	cmd_register_command(&signal_cmd);
	cmd_register_command(&eset_cmd);
	cmd_register_command(&debug_cmd);
	cmd_register_command(&toggle_cmd);
}
