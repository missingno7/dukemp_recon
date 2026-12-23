#define P3_API __declspec(dllexport)
#include "p3/p3_process.h"
#include "p3/p3_system.h"
#include "heap.h"
#include "vprint.h"
#include "p3/if_message.h"
#include "p3/if_sys.h"


vprocess_t::vprocess_t()
{
	set_name("anonymous");
	refs = 0;
	sys_refs = 0;
	state = (proc_state_t)0;
	pending_signal = (proc_signal_t)0;
	priority = 100;
	deallocator = NULL;
	loc_systime = loc_ltime = loc_time = sys_get_time();
	loc_tdelta = 0;
}

vprocess_t::~vprocess_t()
{
}

void vprocess_t::lock()
{
	refs++;
}

void vprocess_t::unlock()
{
	LIST_CHECK();
	refs--;
}

void vprocess_t::update(double tdelta)
{
	loc_ltime = loc_time;
	if (tdelta > 0.5)
		tdelta = 0.5;
	loc_tdelta = tdelta;
	loc_time += tdelta;
}

void vprocess_t::set_name(const char *s)
{
	v_strncpy0(name, s, sizeof(name));
}

void vprocess_t::handler()
{
}

void vprocess_t::system()
{
	if (pending_signal == 1) {
		if (!refs)
			signal((proc_signal_t)2);
		else
			LIST_CHECK();
	}
}

VPRINT(vprocess_t, message)
VPRINT(vprocess_t, warning)
VPRINT(vprocess_t, error)
VPRINT(vprocess_t, verbose)

void vprocess_t::signal(proc_signal_t signal)
{
	pending_signal = signal;
}
