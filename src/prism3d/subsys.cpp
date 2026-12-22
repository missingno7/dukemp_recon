// The process that begins and ends a frame (0x25b30-0x25c95). File name: ours.
#include <stdio.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/main.h"
#include "prism3d/new.h"
#include "prism3d/rend.h"

static cvar_t r_timings = { "r_timings", "0" };
static cvar_t r_fps = { "r_fps", "0" };

subsys_t::subsys_t()
{
	set_name("subsys");
	priority = (unsigned int)-2;
	cvar_register_variable(&r_timings, false);
	cvar_register_variable(&r_fps, false);
}

subsys_t::~subsys_t()
{
}

void subsys_t::read_input()
{
	inp_process();
}

void subsys_t::handler()
{
	if (id == 0) {
		vprocess_t::handler();
		inp_reset_impulses();
		read_input();
		if (!rend_renderer_get_hw_state())
			rend_begin_frame();
	} else {
		char buf[64];

		if (*r_timings.value != '0')
			verbose("%-5.1f ms / %-5.1f fps", loc_tdelta * 1000.0, 1.0 / loc_tdelta);
		sprintf(buf, "%4.3f", 1.0 / loc_tdelta);
		r_fps.set(buf);
		if (!rend_renderer_get_hw_state()) {
			rend_cache_flush();
			rend_props_flush();
			rend_end_frame();
			rend_do_screen_capture();
			rend_swap_clear(3, 0);
			rend_swapbuffers();
		}
		cmd_flush();
	}
}
