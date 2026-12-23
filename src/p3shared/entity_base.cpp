// Base of all entities: name, child list, pins and the property records (evalues) that scripts and the editor see.
#define P3_API __declspec(dllexport)
#include "p3/p3_entity.h"
#include "p3/p3_evalue.h"
#include "p3/p3_system.h"
#include "heap.h"
#include <stddef.h>

static bool name_set(void *e, evalue_def_t *evd, unsigned int, const char *s)
{
	((entity_base_t *)e)->set_name(s);
	return true;
}

static void name_brestore(void *e, evalue_def_t *evd, unsigned int, void *f, long (*read)(void *, void *, unsigned int))
{
	char buf[64];
	unsigned short n;
	read(f, &n, sizeof(n));
	read(f, buf, n);
	buf[n] = '\0';
	((entity_base_t *)e)->set_name(buf);
}

evalue_def_t entity_base_t::evd_name = {
	NULL, "name", 0, "", ET_STRING, 8, sizeof(((entity_base_t *)0)->name), -1, offsetof(entity_base_t, name), -1, -1, NULL,
	me_string_get, name_set, me_gen_remove, me_gen_insert, me_gen_realloc, me_string_diff_orig, me_string_constr, me_gen_destr,
	me_string_bstore, name_brestore, NULL
};

entity_base_t::entity_base_t()
{
	type = 0;
	type_user = 0;
	kill_fn = NULL;
	pin_root = NULL;
	spawn = true;
	replicable = false;
	link = NULL;
	name[0] = '\0';
}

evalue_def_t *entity_base_t::get_evalue_root()
{
	return &evd_name;
}

const char *entity_base_t::get_classname()
{
	return "";
}

entity_base_t::~entity_base_t()
{
}

void entity_base_t::pre_destructor()
{
	for (evalue_def_t *evd = get_evalue_root(); evd; evd = evd->next)
		if (evd->max_table_size >= 0)
			free_evalue_table(evd);
}

pin_t *entity_base_t::next_pin(pin_t *p, bool *accessible)
{
	if (!p) {
		if (pin_root) {
			*accessible = pin_root->is_accessible();
			return pin_root;
		}
	} else if (p->next) {
		*accessible = p->next->is_accessible();
		return p->next;
	}
	return NULL;
}

evalue_def_t *entity_base_t::get_evalue_def(const char *s)
{
	unsigned int hash = v_strhash(s);
	evalue_def_t *evd;
	for (evd = get_evalue_root(); evd; evd = evd->next) {
		if (!(evd->type_flags & 4))
			evaluedef_update(evd);
		if (evd->name_hash == hash && !strcmp(evd->name, s))
			break;
	}
	return evd;
}

unsigned int entity_base_t::get_value(const char *s, unsigned int idx, char *buf, unsigned int size)
{
	evalue_def_t *evd = get_evalue_def(s);
	return evd->get(this, evd, idx, buf, size);
}

bool entity_base_t::set_value(const char *s, const char *value)
{
	evalue_def_t *evd = get_evalue_def(s);
	if (!evd)
		return false;
	return evd->set(this, evd, 0, value);
}

// Appends a value to a table and returns its index, -1 on failure.
int entity_base_t::set_value_table(const char *s, const char *value)
{
	evalue_def_t *evd = get_evalue_def(s);
	if (!evd)
		return -1;
	if (evd->offs_table_size < 0)
		return evd->set(this, evd, 0, value) ? 0 : -1;
	unsigned int n = *(unsigned int *)((char *)this + evd->offs_table_size);
	if (!evd->insert(this, evd, n, 1))
		return -1;
	if (!evd->set(this, evd, n, value)) {
		evd->remove(this, evd, n, 1);
		return -1;
	}
	return n;
}

bool entity_base_t::set_value(const char *s, long idx, const char *value)
{
	evalue_def_t *evd = get_evalue_def(s);
	if (!evd)
		return false;
	return evd->set(this, evd, idx, value);
}

bool entity_base_t::set_value_size(evalue_def_t *evd, unsigned int size)
{
	unsigned int n = *(unsigned int *)((char *)this + evd->offs_table_size);
	bool ok = true;
	if (n > size)
		evd->remove(this, evd, size, n - size);
	else if (n < size)
		ok = evd->insert(this, evd, n, size - n);
	return ok;
}

bool entity_base_t::set_value_size(const char *s, unsigned int size)
{
	evalue_def_t *evd = get_evalue_def(s);
	if (!evd)
		return false;
	return set_value_size(evd, size);
}

void entity_base_t::free_evalue_table(evalue_def_t *evd)
{
	evd->remove(this, evd, 0, *(unsigned int *)((char *)this + evd->offs_table_size));
	if (evd->type_flags & 2) {
		void **table = (void **)((char *)this + evd->offs);
		mem_sys_free(*table);
		*table = NULL;
	}
}

pin_t *entity_base_t::get_pin(const char *s)
{
	bool accessible;
	pin_t *p;
	for (p = next_pin(NULL, &accessible); p; p = next_pin(p, &accessible))
		if (!strcmp(p->name, s))
			break;
	return p;
}

bool entity_base_t::set_pin(const char *s, unsigned long sid, unsigned long uid, long value)
{
	pin_t *p = get_pin(s);
	if (p) {
		p->receive(sid, uid, value);
		return true;
	}
	return false;
}

bool entity_base_t::parent_type(unsigned __int64 t)
{
	return (type & t) != 0;
}

bool entity_base_t::match_type_user(unsigned long t, int mode)
{
	switch (mode) {
	case 0:
		return type_user ? (type_user & t) == type_user : false;
	case 1:
		return type_user ? (type_user & t) == t : false;
	case 2:
		return (type_user & t) != 0;
	case 3:
		return (type_user & t) == 0;
	}
	return false;
}

void entity_base_t::set_name(const char *s)
{
	v_strncpy0(name, s, sizeof(name));
	name_hash = v_strhash(name);
}

void entity_base_t::set_namef(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	v_vsnprintf(name, sizeof(name), fmt, ap);
	name[sizeof(name) - 1] = '\0';
	va_end(ap);
	name_hash = v_strhash(name);
}

const char *entity_base_t::get_default_name()
{
	return "entity";
}

void entity_base_t::regp(pin_t *pin, const char *s)
{
	for (pin_t *p = pin_root; p; p = p->next)
		if (p == pin)
			return;
	pin->next = pin_root;
	pin_root = pin;
	pin->set_name(s);
}

void entity_base_t::unregp(pin_t *pin)
{
	if (pin == pin_root)
		pin_root = pin_root->next;
	else {
		for (pin_t *p = pin_root; p; p = p->next) {
			if (p->next == pin) {
				p->next = pin->next;
				break;
			}
		}
		V_ASSERT(p);  // condition ours
	}
	pin->next = NULL;
}

void entity_base_t::add_child(entity_base_t *e)
{
	e->owner = this;
	e->next_in_context = NULL;
	e->prev_in_context = NULL;
	if (child_list) {
		child_list->prev_in_context = e;
		e->next_in_context = child_list;
	}
	child_list = e;
	e->refs++;
}

void entity_base_t::remove_child(entity_base_t *e)
{
	if (child_list == e) {
		child_list = e->next_in_context;
		if (child_list)
			child_list->prev_in_context = NULL;
	} else {
		for (entity_base_t *p = child_list; p; p = p->next_in_context) {
			if (p->next_in_context == e) {
				p->next_in_context = e->next_in_context;
				if (e->next_in_context)
					e->next_in_context->prev_in_context = p;
				break;
			}
		}
	}
	e->owner = NULL;
	e->next_in_context = NULL;
	e->prev_in_context = NULL;
	e->refs--;
}

// Copies all properties both entities have, as text.
bool entity_base_t::copy_from(entity_base_t *src)
{
	for (evalue_def_t *evd = get_evalue_root(); evd; evd = evd->next) {
		if (evd->type == ET_STRUCT)
			continue;
		evalue_def_t *sevd = src->get_evalue_def(evd->name);
		if (!sevd)
			continue;
		if (evd->max_table_size < 0) {
			char buf[0x800];
			sevd->get(src, sevd, 0, buf, sizeof(buf));
			buf[sizeof(buf) - 1] = '\0';
			evd->set(this, evd, 0, buf);
		} else {
			unsigned int *size = (unsigned int *)((char *)this + evd->offs_table_size);
			unsigned int *ssize = (unsigned int *)((char *)src + sevd->offs_table_size);
			for (unsigned int i = 0; i < *ssize; i++) {
				char buf[0x800];
				sevd->get(src, sevd, 0, buf, sizeof(buf));
				buf[sizeof(buf) - 1] = '\0';
				if (i == *size)
					set_value_table(sevd->name, buf);
				else
					evd->set(this, evd, i, buf);
			}
		}
	}
	return true;
}

bool entity_base_t::edit_evalue_valid(evalue_def_t *)
{
	return true;
}

int entity_base_t::edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &)
{
	return 0;
}

void entity_base_t::edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &)
{
}

bool entity_base_t::edit_draw_icon()
{
	return true;
}

void entity_base_t::edit_set_initial(evalue_def_t *, int)
{
}

void entity_base_t::edit_init()
{
}

bool entity_base_t::edit_val_changed(const char *, int, const char *, const char *)
{
	return false;
}

void entity_base_t::edit_destroy()
{
}

unsigned int entity_base_t::edit_get_color()
{
	return 0;
}

unsigned int entity_base_t::edit_camera_ctrl()
{
	return 0;
}

bool entity_base_t::edit_get_camera(vec3_t *, vec3_t *, float *, float)
{
	return false;
}

bool entity_base_t::edit_check_me(char *, int)
{
	return false;
}

bool entity_base_t::edit_save(void *, const char *, int, vec3_t *, void (*)(void *, const char *, ...))
{
	return false;
}

void entity_base_t::edit_post_save(void *, const char *, int, vec3_t *, void (*)(void *, const char *, ...))
{
}
