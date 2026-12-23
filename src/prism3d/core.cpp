// The process "mm" and its console commands. File name and names: ours, see core.h; names of the commands: their strings.
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "prism3d/core.h"
#include "prism3d/cmd.h"
#include "p3/p3_system.h"

extern unsigned int mem_sys_allocated;
P3_EXPORT void mem_info(unsigned long *phys_total, unsigned long *phys_free, unsigned long *virt_total, unsigned long *virt_free);

static int pool_from_malloc;

static void mm_sys_f()
{
	message("system memory usage : %d bytes", mem_sys_allocated);
}

static void mm_dump_f()
{
	int type = 1;

	for (int i = 1; i < cmd_argc(); i++) {
		for (const char *s = cmd_argv()[i]; *s; s++) {
			switch (*s) {
			case 'b':
				type &= ~3;
				break;
			case 'i':
				type = (type & ~3) | 1;
				break;
			case 'm':
				type = (type & ~3) | 2;
				break;
			case 'h':
				type |= 3;
				break;
			case 'c':
				type ^= 4;
				break;
			case '?':
				message("Flags:");
				message(" u - unused          a - anonymous       c - child");
				message(" m - in memory       h - in hardware     d - imm destroy");
				message(" p - precache-queue  M - in mlru         D - disallowed mlru");
				message(" r - referenced      f - fixed           l - locked");
				return;
			default:
				message("usage: %s ?bimh (help, blocks, items, mlru, hwlru) c (childs)", cmd_argv()[0]);
				return;
			}
		}
	}
	core->mm.log_dump(type);
}

static void mm_flush_f()
{
	int hw_type = -1;

	if (cmd_argc() > 1) {
		if (cmd_argc() > 2 || !strcmp(cmd_argv()[1], "?")) {
			message("usage: %s [ hw-type ]", cmd_argv()[0]);
			return;
		}
		hw_type = v_atoi(cmd_argv()[1]);
	}
	core->mm.hw_free_all(hw_type);
	core->mm.mem_free_all(hw_type);
	core->mm.remove_unreferenced(hw_type);
}

static void mm_defrag_f()
{
	core->mm.hw_free_all(-1);
	core->mm.mem_free_all(-1);
	core->mm.remove_unreferenced(-1);
	core->mm.defragment(0xffffffff);
}

static cmd_t mm_dump_cmd = { "mm_dump", mm_dump_f };
static cmd_t mm_flush_cmd = { "mm_flush", mm_flush_f };
static cmd_t mm_defrag_cmd = { "mm_defrag", mm_defrag_f };
static cmd_t mm_sys_cmd = { "mm_sys", mm_sys_f };

core_t::core_t(void *dll) : dlguard_proc_t(dll)
{
	unsigned long phys_total, phys_free, virt_total, virt_free;
	cvar_t *var;

	strcpy(name, "mm");
	mem_info(&phys_total, &phys_free, &virt_total, &virt_free);
	message("physical memory detected (%dK/%dK)", phys_total >> 10, phys_free >> 10);
	message("virtual memory detected (%dK/%dK)", virt_total >> 10, virt_free >> 10);
	pool_size = max(32 * 1024 * 1024, phys_total * 2 / 3);
	pool_size = min(100 * 1024 * 1024, pool_size);
	var = cvar_get("mm_pool_size");
	if (var) {
		message("using memory pool size cvar override");
		pool_size = v_atoi(var->get_string());
	}
	cmd_register_command(&mm_dump_cmd);
	cmd_register_command(&mm_flush_cmd);
	cmd_register_command(&mm_defrag_cmd);
	cmd_register_command(&mm_sys_cmd);
	message("allocating memory pool (%dK)", pool_size >> 10);
	pool = VirtualAlloc(0, pool_size, MEM_COMMIT, PAGE_READWRITE);
	if (!pool) {
		error("virtual memory allocation failed... error code %d", GetLastError());
		message("using malloc fallback");
		pool = malloc(pool_size);
		pool_from_malloc = 1;
	}
	if (!pool) {
		error("memory allocation failed");
		return;
	}
	pool_index = mm.add_mem_pool(pool, pool_size);
	mm.register_hwtype("shd", 0);
	mm.register_hwtype("gfx", 1);
}

core_t::~core_t()
{
}

void core_t::dll_finish()
{
	mm.hw_free_all(-1);
	mm.mem_free_all(-1);
	mm.remove_unreferenced(-1);
	mm.remove_unreferenced(-1);
	mm.unregister_hwtype(1);
	mm.unregister_hwtype(0);
	mm.remove_mem_pool(pool_index);
	if (pool_from_malloc)
		free(pool);
	else
		VirtualFree(pool, 0, MEM_RELEASE);
}

void core_t::handler()
{
	mm.tick();
}
