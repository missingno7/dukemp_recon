// Process of the input front end. Addresses 0x1c250-0x1c2c8. File name: ours.
#include "prism3d/inp.h"
#include "prism3d/inp_proc.h"

inp_proc_t::inp_proc_t()
{
	set_name("__inp_proc");
}

void inp_proc_t::system()
{
	if (pending_signal == GSIG_term && !refs) {
		inp_shutdown();
		signal(GSIG_kill);
	}
}

void inp_proc_t::handler()
{
	inp_process_force_feedback((float)loc_tdelta);
}
