// Processes: the objects that run once per frame, ordered by priority, and the main loop. Addresses 0x5cb0-0x6231.
// process_store_cfg is the name of the same function in Hard Truck; the other names of functions that are not exported are ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <windows.h>
#include "prism3d/process.h"
#include "prism3d/cmd.h"
#include "prism3d/hw.h"
#include "prism3d/inp.h"
#include "prism3d/sys.h"
#include "prism3d/vfs.h"
#include "p3/p3_process.h"
#include <fcntl.h>
#include <string.h>

struct proc_entry_t {
	vprocess_t *proc;
	unsigned int id;
	unsigned int priority;
};

static void gps_f();
static void sleep_f();
static void wakeup_f();

static cmd_t gps_cmd = { "gps", gps_f };
static cmd_t sleep_cmd = { "sleep", sleep_f };
static cmd_t wakeup_cmd = { "wakeup", wakeup_f };

static char state_name[2][3] = { "R+", "S" };
static char signal_name[4][3] = { "N", "T", "K", "" };
static int next_pid = 1;

static bmem_manager process_mm;
vdatalist_t process_list;
char game_dir[256];

inline proc_entry_t *get_entry(vdatalist_t::node_t *n)
{
	return (proc_entry_t *)vdatalist_t::get_data(n);
}

static void sleep_f()
{
	char **argv = cmd_argv();

	if (cmd_argc() > 1) {
		vprocess_t *p = process_pid_get(v_atoi(argv[1]));

		if (p)
			process_sleep(p);
	}
}

static void wakeup_f()
{
	char **argv = cmd_argv();

	if (cmd_argc() > 1) {
		vprocess_t *p = process_pid_get(v_atoi(argv[1]));

		if (p)
			process_wakeup(p);
	}
}

void process_init()
{
	cmd_register_command(&gps_cmd);
	cmd_register_command(&sleep_cmd);
	cmd_register_command(&wakeup_cmd);
}

void process_set_game(const char *name)
{
	v_strncpy0(game_dir, name, sizeof(game_dir));
}

P3_EXPORT void process_add(vprocess_t *p, unsigned int priority, unsigned int id, void (*deallocator)(vprocess_t *))
{
	vdatalist_t::node_t *n, *pos;
	proc_entry_t *e;

	if (deallocator)
		p->deallocator = deallocator;
	for (n = process_list.get_first(); n; n = process_list.get_next(n)) {
		e = get_entry(n);
		if (priority < e->priority) {
			pos = process_list.insert(n);
			break;
		}
	}
	if (!n)
		pos = process_list.append();
	e = get_entry(pos);
	e->priority = priority;
	e->proc = p;
	e->id = id;
	p->pid = next_pid++;
	p->sys_refs++;
}

P3_EXPORT void process_sleep(vprocess_t *p)
{
	if (p->state == PS_alive)
		p->state = PS_sleeping;
}

P3_EXPORT void process_wakeup(vprocess_t *p)
{
	if (p->state == PS_sleeping) {
		p->state = PS_alive;
		sys_get_timedelta(&p->loc_systime);
		p->loc_tdelta = 0;
	}
}

P3_EXPORT void process_remove(vprocess_t *p)
{
	vdatalist_t::node_t *n;

	for (n = process_list.get_first(); n; n = process_list.get_next(n))
		if (get_entry(n)->proc == p)
			break;
	v_assert(n);
	verbose("<cor> gproc [%d] (%s) killed", p->pid, p->name);
	if (!--p->sys_refs) {
		if (p->deallocator)
			p->deallocator(p);
		else
			delete p;
	}
	process_list.remove_pos(n);
}

// Empties the configuration file; the variables and the bindings are then appended to it.
void process_store_cfg()
{
	char name[] = "config.cfg";
	void *f = vfs_open(name, _O_WRONLY | _O_CREAT | _O_TRUNC, 0666);

	if (f)
		vfs_close(f);
	v_assert(name[0]);
	cvar_store(name);
	inp_store_bindings(name);
}

P3_EXPORT void process_delete_all()
{
	vdatalist_t::node_t *n;

	process_store_cfg();
	for (n = process_list.get_first(); n; n = process_list.get_next(n))
		get_entry(n)->proc->signal(GSIG_term);
}

// One turn of the main loop. Returns 0 at the end of the program.
int process_frame()
{
	vdatalist_t::node_t *n;
	MSG msg;

	sys_frame();
	n = process_list.get_first();
	while (n) {
		vdatalist_t::node_t *next = process_list.get_next(n);
		vprocess_t *p = get_entry(n)->proc;

		switch (p->pending_signal) {
		case GSIG_kill:
			process_remove(p);
			break;
		}
		n = next;
	}
	for (n = process_list.get_first(); n; n = process_list.get_next(n)) {
		vprocess_t *p = get_entry(n)->proc;

		p->id = get_entry(n)->id;
		if (p->state == PS_alive && p->pending_signal == GSIG_none) {
			p->update(sys_get_lastdelta());
			p->handler();
		}
		p->system();
	}
	hw_frame();
	while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
		if (msg.message == WM_QUIT)
			return 0;
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	if (inp_active && inp_get_mouse_state() == 1)
		inp_cursor_reset_lazy();
	return process_list.get_count();
}

void process_run()
{
	while (process_frame())
		;
}

P3_EXPORT vprocess_t *process_get(const char *name)
{
	vdatalist_t::node_t *n;

	for (n = process_list.get_first(); n; n = process_list.get_next(n)) {
		proc_entry_t *e = get_entry(n);

		if (!strcmp(name, e->proc->name))
			return e->proc;
	}
	return 0;
}

P3_EXPORT vprocess_t *process_pid_get(unsigned int pid)
{
	vdatalist_t::node_t *n;

	for (n = process_list.get_first(); n; n = process_list.get_next(n))
		if (pid == get_entry(n)->proc->pid)
			return get_entry(n)->proc;
	return 0;
}

void process_mm_init()
{
	vdatalist_t::init_mm_only(sizeof(proc_entry_t), 16, &process_mm);
	process_list.init_mm(&process_mm);
}

static void gps_f()
{
	vdatalist_t::node_t *n;

	message("pid   pri         id  stat  sig name");
	message("---------------------------------------");
	for (n = process_list.get_first(); n; n = process_list.get_next(n)) {
		proc_entry_t *e = get_entry(n);
		vprocess_t *p = e->proc;

		message("%.5d #%08x  %-3d %-5s %-3s %-9s", p->pid, e->priority, e->id, state_name[p->state], signal_name[p->pending_signal], p->name);
	}
}
