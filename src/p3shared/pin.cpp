// Pins connect entities: an output pin sends its value along its wires to the named entities.
#define P3_API __declspec(dllexport)
#include "p3/p3_evalue.h"
#include "p3/p3_system.h"
#include "heap.h"

wire_t::wire_t()
{
	next = NULL;
	dest_name[0] = '\0';
}

pin_t::pin_t()
{
	name[0] = '\0';
	wires = NULL;
	next = NULL;
	changed = 0;
	value = 0;
	origin_uid = -1;
	origin_sid = -1;
	assignment = PA_input;
	accessible = true;
	type = (pin_type_t)0;
}

pin_t::~pin_t()
{
	wire_t *w = wires;
	while (w) {
		wire_t *old = w;
		w = w->next;
		delete old;
	}
}

void pin_t::reset()
{
	changed = 0;
}

void pin_t::connect(const char *dest)
{
	wire_t *w = new wire_t;
	v_strncpy0(w->dest_name, dest, sizeof(w->dest_name));
	w->next = wires;
	wires = w;
}

void pin_t::disconnect(const char *dest)
{
	wire_t *w;
	if (wires) {
		wire_t *prev = wires;
		if (!strcmp(dest, wires->dest_name)) {
			w = wires;
			wires = w->next;
			delete w;
			return;
		}
		for (; prev->next; prev = prev->next) {
			if (!strcmp(dest, prev->next->dest_name)) {
				w = prev->next;
				prev->next = w->next;
				delete w;
				return;
			}
		}
	}
}

void pin_t::disconnect_all()
{
	wire_t *w = wires;
	while (w) {
		wire_t *old = w;
		w = w->next;
		delete old;
	}
	wires = NULL;
}

void pin_t::receive(unsigned long sid, unsigned long uid, unsigned long v)
{
	value = v;
	origin_uid = uid;
	origin_sid = sid;
	set();
}

void pin_t::send(unsigned long sid, unsigned long uid, unsigned long v)
{
	value = v;
	origin_uid = uid;
	origin_sid = sid;
	set();
}

void pin_t::set()
{
	changed = 1;
}

void pin_t::set_name(const char *s)
{
	strcpy(name, s);
}

void pin_t::set_access(bool b)
{
	accessible = b;
}

bool pin_t::is_accessible()
{
	return accessible;
}

void pin_t::assign(pin_assign_t a)
{
	assignment = a;
}

void pin_t::set_type(pin_type_t t)
{
	type = t;
}

// Adds the values received instead of keeping the last one.
void pin_acc_t::receive(unsigned long sid, unsigned long uid, unsigned long v)
{
	value += v;
	origin_uid = uid;
	origin_sid = sid;
	set();
}
