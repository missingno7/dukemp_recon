// Entities that live in a world: signals, child initialisation, inventory, stored and network state.
#define P3_API __declspec(dllexport)
#include "p3/p3_entity.h"
#include "p3/p3_evalue.h"
#include "p3/p3_process.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_spawn.h"
#include "p3/if_srv.h"
#include "p3/if_vfs.h"
#include "heap.h"
#include "me_ops.h"
#include "vprint.h"
#include <stddef.h>

typedef void (__cdecl *spawn_set_pin_t)(const char *, unsigned long, unsigned long, unsigned long);
typedef void (__cdecl *srv_kill_t)(entity_proc_t *, entity_t *);
typedef long (__cdecl *srv_net_receive_t)(entity_proc_t *, void *, unsigned int);

struct latch_t {  // inferred; data waiting for the next network packet
	unsigned short size;
	char data[64];
};

static long mbio_write(void *, const void *, unsigned int);
static long mbio_read(void *, void *, unsigned int);

static const bool def_run_visible = false;

evalue_def_t entity_t::evd_run_visible = {
	entity_base_t::last_evalue_def(), "run_visible", 0, &def_run_visible, ET_BOOL, 1, sizeof(bool), -1, offsetof(entity_t, run_visible), -1, -1, NULL,
	ME_BOOL, NULL
};

entity_t::entity_t()
{
	next = NULL;
	prev = NULL;
	owner = NULL;
	next_in_context = NULL;
	prev_in_context = NULL;
	child_list = NULL;
	server = NULL;
	rpl_data = NULL;
	refs = 0;
	serialize_request = false;
	c_role = NET_none;
	s_role = NET_none;
	pending_signal = SIG_none;
	run_visible = false;
	state = ES_active;
	tid = -1;
	sid = -1;
	uid = -1;
	tc_handler = 0;
	storeable_state = 1;
	is_root = 0;
	replicated = 0;
	srv_replicated = 0;
	have_pre_draw = 0;
	run_level = 2;
}

evalue_def_t *entity_t::get_evalue_root()
{
	return &evd_run_visible;
}

entity_t::~entity_t()
{
	reliable_latch.remove_all();
	unreliable_latch.remove_all();
}

void entity_t::handler()
{
}

void entity_t::c_handler()
{
}

void entity_t::s_handler()
{
}

void entity_t::system()
{
	if (pending_signal)
		sig_system();
}

// An entity that has to go takes its children with it and is removed once nothing refers to it.
void entity_t::sig_system()
{
	if (pending_signal == SIG_term) {
		if (!child_list && !refs)
			signal(SIG_kill);
		else
			for (entity_base_t *e = child_list; e; e = e->next_in_context)
				((entity_t *)e)->signal(SIG_term);
	}
}

void entity_t::post_construct()
{
}

void entity_t::pre_init()
{
}

void entity_t::init()
{
}

void entity_t::post_init()
{
}

void entity_t::pre_destroy()
{
	drop_all();
}

void entity_t::destroy()
{
}

void entity_t::post_destroy()
{
	if (owner)
		owner->remove_child(this);
}

void entity_t::pre_init_all()
{
	pre_init();
	for (entity_base_t *e = child_list; e; e = e->next_in_context)
		((entity_t *)e)->pre_init_all();
}

void entity_t::init_all()
{
	init();
	for (entity_base_t *e = child_list; e; e = e->next_in_context)
		((entity_t *)e)->init_all();
}

void entity_t::post_init_all()
{
	post_init();
	for (entity_base_t *e = child_list; e; e = e->next_in_context)
		((entity_t *)e)->post_init_all();
}

void entity_t::pre_destroy_all()
{
	pre_destroy();
	entity_base_t *e = child_list;
	while (e) {
		entity_base_t *next = e->next_in_context;
		((entity_t *)e)->pre_destroy_all();
		e = next;
	}
}

void entity_t::destroy_all()
{
	destroy();
	entity_base_t *e = child_list;
	while (e) {
		entity_base_t *next = e->next_in_context;
		((entity_t *)e)->destroy_all();
		e = next;
	}
}

void entity_t::post_destroy_all()
{
	post_destroy();
	entity_base_t *e = child_list;
	while (e) {
		entity_base_t *next = e->next_in_context;
		((entity_t *)e)->post_destroy_all();
		e = next;
	}
}

void entity_t::do_destroy()
{
	pre_destroy_all();
	destroy_all();
	post_destroy_all();
}

void entity_t::do_init()
{
	pre_init_all();
	init_all();
	post_init_all();
}

void entity_t::client_init()
{
}

void entity_t::client_destroy()
{
}

void entity_t::proc_insert()
{
}

void entity_t::proc_remove()
{
}

void entity_t::pre_draw()
{
}

void entity_t::draw(const vec3_t &)
{
}

void entity_t::use(entity_t *)
{
}

void entity_t::possess(entity_t *e)
{
	e->refs++;
	inventory.insert(e);
	e->owner = this;
	e->possessed();
}

void entity_t::drop(entity_t *e)
{
	e->dropped();
	e->owner = NULL;
	inventory.remove_pos(inventory.find_ptr(e, NULL));
	e->refs--;
}

void entity_t::possessed()
{
}

void entity_t::dropped()
{
}

void entity_t::drop_all()
{
	vptrlist_t::node_t *n = inventory.get_first();
	while (n) {
		entity_t *e = (entity_t *)vptrlist_t::get_ptr(n);
		n = inventory.get_next(n);
		drop(e);
		if (!e->pending_signal)
			((srv_kill_t)srv_kill)(e->server, e);
	}
}

// Sends the changed output pins along their wires.
void entity_t::pin_io()
{
	bool accessible;
	for (pin_t *p = next_pin(NULL, &accessible); p; p = next_pin(p, &accessible)) {
		if (p->assignment == PA_output && p->changed) {
			for (wire_t *w = p->wires; w; w = w->next)
				((spawn_set_pin_t)spawn_set_pin)(w->dest_name, p->origin_sid, p->origin_uid, p->value);
			p->reset();
		}
	}
}

// Links the entity and everything below it into one list, breadth first.
entity_t *entity_t::make_llist()
{
	entity_t *last = this;
	entity_t *e = this;
	llist = NULL;
	for (; e; e = e->llist) {
		if (e->child_list) {
			for (entity_t *c = (entity_t *)e->child_list; c; c = (entity_t *)c->next_in_context) {
				last->llist = c;
				last = c;
			}
			last->llist = NULL;
		}
	}
	return this;
}

void entity_t::signal(ent_signal_t s)
{
	pending_signal = s;
}

long entity_t::net_send(const void *data, unsigned int size, bool reliable)
{
	vdatalist_t *latch = reliable ? &reliable_latch : &unreliable_latch;
	vdatalist_t::node_t *n = latch->get_last();
	while (size > 0) {
		latch_t *l;
		if (!n) {
			l = (latch_t *)vdatalist_t::get_data(latch->append());
			l->size = 0;
		} else
			l = (latch_t *)vdatalist_t::get_data(n);
		unsigned int len = sizeof(l->data) - l->size;
		if (size < len)
			len = size;
		memcpy(l->data + l->size, data, len);
		l->size += len;
		data = (const char *)data + len;
		size -= len;
		n = NULL;
	}
	return size;
}

bool entity_t::alive()
{
	return !pending_signal && !((vprocess_t *)server)->pending_signal;
}

long entity_t::net_receive(void *data, unsigned int size)
{
	return ((srv_net_receive_t)srv_net_receive)(server, data, size);
}

void entity_t::store_state(void *f)
{
	for (evalue_def_t *evd = get_evalue_root(); evd; evd = evd->next) {
		if (evd->type == ET_STRUCT)
			continue;
		if (evd->offs_table_size < 0)
			evd->bstore(this, evd, 0, f, vfs_write);
		else {
			unsigned int *size = (unsigned int *)((char *)this + evd->offs_table_size);
			unsigned short n = *size;
			vfs_write(f, &n, sizeof(n));
			for (unsigned int i = 0; i < *size; i++)
				evd->bstore(this, evd, i, f, vfs_write);
		}
	}
}

void entity_t::restore_state(void *f)
{
	for (evalue_def_t *evd = get_evalue_root(); evd; evd = evd->next) {
		if (evd->type == ET_STRUCT)
			continue;
		if (evd->offs_table_size < 0)
			evd->brestore(this, evd, 0, f, vfs_read);
		else {
			unsigned short size;
			vfs_read(f, &size, sizeof(size));
			if (size) {
				unsigned int n = size;
				evd->insert(this, evd, 0, n);
				for (unsigned int i = 0; i < n; i++)
					evd->brestore(this, evd, i, f, vfs_read);
			}
		}
	}
}

void entity_t::store_user_state(void *)
{
}

void entity_t::restore_user_state(void *)
{
}

void entity_t::net_send_state(void *f)
{
	char buf[0x8000];
	mbio_t m;
	m.open(buf, sizeof(buf));
	for (evalue_def_t *evd = get_evalue_root(); evd; evd = evd->next) {
		if (evd->type == ET_STRUCT)
			continue;
		if (evd->offs_table_size < 0)
			evd->bstore(this, evd, 0, &m, mbio_write);
		else {
			unsigned short n = *(unsigned int *)((char *)this + evd->offs_table_size);
			unsigned short size = v_le16(n);
			mbio_write(&m, &size, sizeof(size));
			for (unsigned int i = 0; i < n; i++)
				evd->bstore(this, evd, i, &m, mbio_write);
		}
	}
	vfs_write(f, buf, (char *)m.tell() - buf);
}

static long mbio_write(void *f, const void *data, unsigned int size)
{
	((mbio_t *)f)->write(data, size);
	return size;
}

void entity_t::net_receive_state(void *f)
{
	char buf[0x8000];
	int size = vfs_read(f, buf, sizeof(buf));
	if (size >= 0) {
		mbio_t m;
		m.open(buf, size);
		for (evalue_def_t *evd = get_evalue_root(); evd; evd = evd->next) {
			if (evd->type == ET_STRUCT)
				continue;
			if (evd->offs_table_size < 0)
				evd->brestore(this, evd, 0, &m, mbio_read);
			else {
				unsigned short size;
				mbio_read(&m, &size, sizeof(size));
				unsigned int n = size;
				evd->insert(this, evd, 0, n);
				for (unsigned int i = 0; i < n; i++)
					evd->brestore(this, evd, i, &m, mbio_read);
			}
		}
	}
}

static long mbio_read(void *f, void *data, unsigned int size)
{
	((mbio_t *)f)->read(data, size);
	return size;
}

void entity_t::net_send_user_state(void *)
{
}

void entity_t::net_receive_user_state(void *)
{
}

void entity_t::net_send_update()
{
}

void entity_t::net_recv_update(bool)
{
}

VPRINT(entity_t, message)
VPRINT(entity_t, warning)
VPRINT(entity_t, error)
VPRINT(entity_t, verbose)
