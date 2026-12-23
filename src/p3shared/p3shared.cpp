// Start and end of the engine library. File name: ours.
#define P3_API __declspec(dllexport)
#include <windows.h>
#include "p3/p3_containers.h"
#include "p3/p3_system.h"
#include "p3/p3_image.h"
#include "p3/p3_zlib.h"
#include "p3/p3_process.h"
#include "p3/p3_entity.h"
// Order of the interfaces: variables without initializer stand in .bss by a hash of their names, and of two names with the same hash the later declared one comes first (as in game_dll.cpp).
#include "p3/if_sys.h"
#include "p3/if_snd.h"
#include "p3/if_snd2.h"
#include "p3/if_vfs.h"
#include "p3/if_cdl.h"
#include "p3/if_cmd.h"
#include "p3/if_cvar.h"
#include "p3/if_mm.h"
#include "p3/if_ci.h"
#include "p3/if_tmr.h"
#include "p3/if_rend.h"
#include "p3/if_spawn.h"
#include "p3/if_message.h"
#include "p3/if_inp.h"
#include "p3/if_impulse.h"
#include "p3/if_srv.h"
#include "p3/if_decal.h"
#include "p3/if_process.h"
#include "p3/if_phys.h"
#include "heap.h"

// The loader glue in *_if.cpp; the argument is the module handle of the host.
void mem_if_init(void *);
void vfs_if_init(void *);
void sys_if_init(void *);
void r_if_init(void *);
void snd_if_init(void *);
void snd2_if_init(void *);
void spawn_if_init(void *);
void messages_if_init(void *);
void cmd_if_init(void *);
void inp_if_init(void *);
void vprocess_if_init(void *);
void decal_if_init(void *);
void srv_if_init(void *);
void phys_if_init(void *);

// List items of the forces and movement packets of all objects
bmem_manager *force_mm;
bmem_manager *accel_mm;

void p3shared_init(void *host)
{
	mem_if_init(host);
	vfs_if_init(host);
	sys_if_init(host);
	r_if_init(host);
	snd_if_init(host);
	snd2_if_init(host);
	spawn_if_init(host);
	messages_if_init(host);
	cmd_if_init(host);
	inp_if_init(host);
	vprocess_if_init(host);
	decal_if_init(host);
	srv_if_init(host);
	phys_if_init(host);
	if (cdl_param("-nocpu", 1) >= 0) {
		p3d_init_cpu_trampoline_pre();
		p3d_init_cpu_trampoline(CPU_FPU, true, true);
	} else {
		p3d_init_cpu_trampoline_pre();
		message("<p3shared_init> detecting cpu...");
		unsigned int flags = p3d_identify_cpu();
		unsigned int speed = p3d_get_cpu_speed();
		message("<p3shared_init> %s [%s] at ~%uMHz.", p3d_get_cpu_vendor(), p3d_get_cpu_name(), speed);
		p3d_init_cpu_trampoline(flags, true, false);
	}
	rgb_init();
	z_inflate_global_init();
	force_mm = new bmem_manager;
	vdatalist_t::init_mm_only(sizeof(object_force_t), 256, force_mm);
	accel_mm = new bmem_manager;
	vdatalist_t::init_mm_only(sizeof(accel_t), 16, accel_mm);
}

extern "C" __declspec(dllexport) int DLL_register(dlguard_proc_t *host, void *)
{
	p3shared_init(host->dll_handle);
	return 0;
}

void p3shared_shutdown()
{
	delete force_mm;
	delete accel_mm;
	z_inflate_global_shutdown();
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	p3shared_shutdown();
}

// The interface tables were part of this source file, as in the other modules.
#include "vexgen/mem_if.cpp"
#include "vexgen/vfs_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/snd_if.cpp"
#include "vexgen/snd2_if.cpp"
#include "vexgen/spawn_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/inp_if.cpp"
#include "vexgen/phys_if.cpp"
#include "vexgen/srv_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/decal_if.cpp"
