// Process of the renderer (0x26f60-0x26fe6). File name: ours.
#include "prism3d/rend.h"
#include "prism3d/rend_proc.h"
#include "prism3d/new.h"

rend_proc_t::rend_proc_t()
{
	set_name("__rend_proc");
}

void rend_proc_t::system()
{
	if (pending_signal) {
		if (renderer && renderer->current_renderer && renderer->current_renderer->current_mode)
			renderer->mode_shutdown();
		if (!refs) {
			if (renderer) {
				wnd_lock--;
				renderer->shutdown();
				renderer = 0;
				rend_pump_messages();
				wnd_lock++;
			}
			signal(GSIG_kill);
		}
	}
}
