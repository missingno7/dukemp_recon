// Process of the sound system (0x220a0-0x22135). File name: ours.
#include "prism3d/snd.h"
#include "prism3d/snd_proc.h"
#include "prism3d/new.h"
#include "p3/if_mm.h"

snd_proc_t::snd_proc_t()
{
	set_name("__snd_proc");
}

void snd_proc_t::system()
{
	if (pending_signal && !refs) {
		mm_mem_free_unreferenced_ops(snd_sys_get_sound_ops());
		mm_hw_free_unreferenced_ops(snd_sys_get_sound_ops());
		if (!mm_remove_unreferenced_ops(snd_sys_get_sound_ops())) {
			if (snd_device && snd_device->state != HS_shutdown) {
				snd_device->shutdown();
				snd_device = 0;
			}
			snd_sys_shutdown();
			signal(GSIG_kill);
		}
	}
}

void snd_proc_t::handler()
{
	snd_sys_check_playlist();
}
