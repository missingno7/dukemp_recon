#define P3_API __declspec(dllexport)
#include <new>
#include "p3/p3_process.h"
#include "heap.h"
#include "p3/if_sys.h"
#include "p3/if_tmr.h"

typedef unsigned __int64 (__cdecl *tmr_read_t)();

static bmem_manager *timer_mm;
static vdatalist_t *timers;

vtimer_t::vtimer_t()
{
	total = 0;
	start();
}

void vtimer_t::start()
{
	last = ((tmr_read_t)tmr_read)();
	running = true;
}

void vtimer_t::stop()
{
	running = false;
}

void vtimer_t::update()
{
	update(((tmr_read_t)tmr_read)());
}

void vtimer_t::update(unsigned __int64 now)
{
	delta = now - last;
	total += delta;
	last = now;
}

vtimer_t *vtmr_new()
{
	vdatalist_t::node_t *n = timers->insert();
	vtimer_t *t = (vtimer_t *)vdatalist_t::get_data(n);
	t->node = n;
	new (t) vtimer_t;
	return t;
}

void vtmr_delete(vtimer_t *t)
{
	vdatalist_t::node_t *n = t->node;
	timers->remove_pos(n);
}

void vtmr_update(unsigned __int64 now)
{
	for (vdatalist_t::node_t *n = timers->get_first(); n; n = timers->get_next(n)) {
		vtimer_t *t = (vtimer_t *)vdatalist_t::get_data(n);
		t->update(now);
	}
}

void vtmr_init()
{
	timer_mm = new bmem_manager;
	timers = new vdatalist_t;
	vdatalist_t::init_mm_only(sizeof(vtimer_t), 16, timer_mm);
	timers->init_mm(timer_mm);
}

void vtmr_shutdown()
{
	LIST_CHECK();
	delete timers;
	delete timer_mm;
}
