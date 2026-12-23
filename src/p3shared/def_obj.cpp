// Object of a definition pool: named string values and nested objects.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#include "p3/p3_defs.h"
#include "p3/p3_entity.h"
#include "p3/p3_system.h"
#include "p3/if_vfs.h"
#include "heap.h"
#include "me_ops.h"
#include "def_name.h"
#include <new>
#include <stddef.h>
#include <string.h>

static vec3_t default_point(0.0f, 0.0f, 0.0f);
static vec4_t default_color(0.0f, 0.0f, 0.0f, 0.0f);
static rect_t default_rect(0.0f, 0.0f, 0.0f, 0.0f);
static bool default_bool = false;
static int default_int = 0;
static float default_real = 0;

// The entity value functions convert between text and values; this entity holds the value.
class def_value_t : public entity_t {
public:
	vec3_t point;  // 0xe4
	vec4_t color;  // 0xf0
	float real;    // 0x100
	int integer;   // 0x104
	bool boolean;  // 0x108
	rect_t rect;   // 0x10c
};

static def_value_t temp;

#define DEF_VALUE(var, next, name, orig, type, field, ops) \
static evalue_def_t var = { next, name, 0, orig, type, 0, sizeof(((def_value_t *)0)->field), -1, offsetof(def_value_t, field), -1, -1, NULL, ops, NULL }

DEF_VALUE(evd_anglepoint, NULL, "anglepoint", &default_point, ET_ANGLEPOINT, point, ME_POINT);
DEF_VALUE(evd_bool, &evd_anglepoint, "bool", &default_bool, ET_BOOL, boolean, ME_BOOL);
DEF_VALUE(evd_color, &evd_bool, "color", &default_color, ET_COLOR, color, ME_POINT);
DEF_VALUE(evd_int, &evd_color, "int", &default_int, ET_INT, integer, ME_INT);
DEF_VALUE(evd_point, &evd_int, "point", &default_point, ET_POINT, point, ME_POINT);
DEF_VALUE(evd_real, &evd_point, "real", &default_real, ET_REAL, real, ME_REAL);
DEF_VALUE(evd_rect, &evd_rect, "rect", &default_rect, ET_RECT, rect, ME_RECT);

static void write_quoted(void *file, const char *s);

def_obj_t::def_obj_t(bmem_manager *mm_bases, bmem_manager *mm_entries)
{
	bases.init_mm(mm_bases);
	entries.init_mm(mm_entries);
	locks = 0;
	pool = NULL;
	children = new def_pool_t(this);
	clear();
}

def_obj_t::~def_obj_t()
{
	clear();
	if (pool)
		pool->count--;
	delete children;
}

void def_obj_t::init_mm_only(bmem_manager *mm_bases, bmem_manager *mm_entries)
{
	vdatalist_t bases;
	vdatahash_t entries;
	entries.init_mm_only(sizeof(def_entry_t), 16, mm_entries);
	bases.init_mm_only(sizeof(((def_obj_t *)0)->name), 16, mm_bases);
}

void def_obj_t::lock()
{
	locks++;
}

void def_obj_t::unlock()
{
	if (--locks == 0)
		delete this;
}

void def_obj_t::clear()
{
	while (bases.get_first())
		bases.remove_first();
	for (const vdatalist_t::node_t *n = entries.elements()->get_first(); n; n = entries.elements()->get_next(n))
		((def_entry_t *)vdatalist_t::get_data(n))->value.~dstring_t();
	entries.clear();
	children->clear();
}

def_entry_t *def_obj_t::find(const char *name, int i)
{
	char buf[64];
	const char *s = indexed_name(buf, sizeof(buf), name, i);
	return (def_entry_t *)entries.find(s, strlen(s));
}

void *def_obj_t::get_udata(const char *name, int i)
{
	def_entry_t *e = find(name, i);
	return e ? e->udata : NULL;
}

const char *def_obj_t::get_value(const char *name, int i)
{
	def_entry_t *e = find(name, i);
	return e ? e->value.get_text() : "";
}

const char *def_obj_t::get_dvalue(const char *name, const char *def, int i)
{
	def_entry_t *e = find(name, i);
	return e ? e->value.get_text() : def;
}

#define DEF_GET(evd, field, def) \
	def_entry_t *e = find(name, i); \
	if (e) { \
		evd.set(&temp, &evd, 0, e->value.get_text()); \
		return temp.field; \
	} \
	return def

vec3_t def_obj_t::get_anglepoint(const char *name, int i)
{
	DEF_GET(evd_anglepoint, point, default_point);
}

bool def_obj_t::get_bool(const char *name, int i)
{
	DEF_GET(evd_bool, boolean, default_bool);
}

vec4_t def_obj_t::get_color(const char *name, int i)
{
	DEF_GET(evd_color, color, default_color);
}

int def_obj_t::get_int(const char *name, int i)
{
	DEF_GET(evd_int, integer, default_int);
}

vec3_t def_obj_t::get_point(const char *name, int i)
{
	DEF_GET(evd_point, point, default_point);
}

float def_obj_t::get_real(const char *name, int i)
{
	DEF_GET(evd_real, real, default_real);
}

rect_t def_obj_t::get_rect(const char *name, int i)
{
	DEF_GET(evd_rect, rect, default_rect);
}

void def_obj_t::set_udata(const char *name, void *udata, int i)
{
	def_entry_t *e = find(name, i);
	if (!e)
		add(name, "", udata, i);
	else
		e->udata = udata;
}

void def_obj_t::set_value(const char *name, const char *value, int i)
{
	def_entry_t *e = find(name, i);
	if (!e)
		add(name, value, NULL, i);
	else
		e->value.set(value);
}

#define DEF_SET(evd, field) \
	char buf[128]; \
	def_entry_t *e = find(name, i); \
	if (!e) \
		e = add(name, "", NULL, i); \
	temp.field = value; \
	evd.get(&temp, &evd, 0, buf, sizeof(buf)); \
	e->value.set(buf)

void def_obj_t::set_anglepoint(const char *name, const vec3_t &value, int i)
{
	DEF_SET(evd_anglepoint, point);
}

void def_obj_t::set_bool(const char *name, bool value, int i)
{
	DEF_SET(evd_bool, boolean);
}

void def_obj_t::set_color(const char *name, const vec4_t &value, int i)
{
	DEF_SET(evd_color, color);
}

void def_obj_t::set_int(const char *name, int value, int i)
{
	DEF_SET(evd_int, integer);
}

void def_obj_t::set_point(const char *name, const vec3_t &value, int i)
{
	DEF_SET(evd_point, point);
}

void def_obj_t::set_real(const char *name, float value, int i)
{
	DEF_SET(evd_real, real);
}

void def_obj_t::set_rect(const char *name, const rect_t &value, int i)
{
	DEF_SET(evd_rect, rect);
}

def_entry_t *def_obj_t::add(const def_entry_t *src)
{
	def_entry_t *e = find(src->name, -1);
	if (!e) {
		e = (def_entry_t *)entries.put(src->name, strlen(src->name));
		new(&e->value) dstring_t;
	}
	strcpy(e->name, src->name);
	e->value.set(src->value.get_text());
	e->udata = src->udata;
	return e;
}

def_entry_t *def_obj_t::add(const char *name, const char *value, void *udata, int i)
{
	char buf[64];
	def_entry_t e;
	v_strncpy0(e.name, indexed_name(buf, sizeof(buf), name, i), sizeof(e.name));
	e.value.set(value);
	e.udata = udata;
	return add(&e);
}

bool def_obj_t::remove(const char *name)
{
	def_entry_t *e = (def_entry_t *)entries.find(name, strlen(name));
	if (e) {
		e->value.~dstring_t();
		entries.remove_key(name, strlen(name));
		return true;
	}
	return false;
}

const char *def_obj_t::get_entry_first(void **pos)
{
	const vdatalist_t::node_t *n = entries.elements()->get_first();
	if (n && pos) {
		*pos = (void *)entries.elements()->get_next(n);
		return (const char *)vdatalist_t::get_data(n);
	}
	return NULL;
}

const char *def_obj_t::get_entry_next(void **pos)
{
	const char *name = NULL;
	if (pos) {
		const vdatalist_t::node_t *n = (const vdatalist_t::node_t *)*pos;
		if (n) {
			name = (const char *)vdatalist_t::get_data(n);
			*pos = (void *)entries.elements()->get_next(n);
		}
	}
	return name;
}

void def_obj_t::replace(def_obj_t *src)
{
	clear();
	const vdatalist_t::node_t *n;
	for (n = src->entries.elements()->get_first(); n; n = src->entries.elements()->get_next(n))
		add((const def_entry_t *)vdatalist_t::get_data(n));
	for (n = src->bases.get_first(); n; n = src->bases.get_next(n))
		strcpy((char *)vdatalist_t::get_data(bases.append()), (const char *)vdatalist_t::get_data(n));
}

void def_obj_t::copy(def_obj_t *src)
{
	for (const vdatalist_t::node_t *n = src->entries.elements()->get_first(); n; n = src->entries.elements()->get_next(n))
		add((const def_entry_t *)vdatalist_t::get_data(n));
	for (const vptrlist_t::node_t *c = src->get_children()->get_list()->get_first(); c; c = src->get_children()->get_list()->get_next(c)) {
		def_obj_t *child = (def_obj_t *)vptrlist_t::get_ptr(c);
		def_obj_t *own = get_children()->find(child->name, -1);
		if (!own) {
			own = get_children()->new_object(child->name, -1);
			get_children()->add_object(own);
		}
		own->copy(child);
	}
}

// Copies what `except` does not have.
void def_obj_t::copy_unique(def_obj_t *src, def_obj_t *except)
{
	for (const vdatalist_t::node_t *n = src->entries.elements()->get_first(); n; n = src->entries.elements()->get_next(n)) {
		const def_entry_t *e = (const def_entry_t *)vdatalist_t::get_data(n);
		if (!except->find(e->name, -1))
			add(e);
	}
	for (const vptrlist_t::node_t *c = src->get_children()->get_list()->get_first(); c; c = src->get_children()->get_list()->get_next(c)) {
		def_obj_t *child = (def_obj_t *)vptrlist_t::get_ptr(c);
		def_obj_t *other = except->get_children()->find(child->name, -1);
		if (!other) {
			def_obj_t *own = get_children()->find(child->name, -1);
			if (!own) {
				own = get_children()->new_object(child->name, -1);
				get_children()->add_object(own);
			}
			own->copy(child);
		} else {
			def_obj_t *own = get_children()->find(child->name, -1);
			if (!own) {
				own = get_children()->new_object(child->name, -1);
				get_children()->add_object(own);
			}
			own->copy_unique(child, other);
		}
	}
}

void def_obj_t::inherit(def_obj_t *base)
{
	copy(base);
	strcpy((char *)vdatalist_t::get_data(bases.append()), base->name);
	for (const vdatalist_t::node_t *n = base->bases.get_first(); n; n = base->bases.get_next(n))
		strcpy((char *)vdatalist_t::get_data(bases.append()), (const char *)vdatalist_t::get_data(n));
}

bool def_obj_t::based_on(const char *name)
{
	for (const vdatalist_t::node_t *n = bases.get_first(); n; n = bases.get_next(n))
		if (!stricmp((const char *)vdatalist_t::get_data(n), name))
			return true;
	return false;
}

const char *def_obj_t::get_name()
{
	return name;
}

def_pool_t *def_obj_t::get_children()
{
	return children;
}

bool def_obj_t::parse(text_parser_t *parser)
{
	char line[0x800];
	arg_t arg;
	arg_t arg2;
	while (!parser->finished_reading()) {
		if (!parser->read_line(line, sizeof(line)))
			continue;
		arg.separate(line, ':', -1, true, false);
		if (*arg.argv[0] == '}')
			return true;
		if (strstr(arg.argv[0], "def") || strstr(arg.argv[0], "extdefs")) {
			arg2.separate(line, ' ', -1, true, false);
			if (!stricmp(arg2.argv[0], "def") || !stricmp(arg2.argv[0], "extdefs")) {
				parser->undo_read();
				if (!children->parse(parser, true))
					return false;
			}
		}
		if (arg.argc < 2)
			add(arg.argv[0], "", NULL, -1);
		else {
			char *value = v_skip_wspace(strchr(line, ':') + 1);
			arg2.separate(value, '\0', -1, true, false);
			add(arg.argv[0], arg2.argv[0], NULL, -1);
		}
	}
	return false;
}

void def_obj_t::write_to(void *file)
{
	for (const vdatalist_t::node_t *n = entries.elements()->get_first(); n; n = entries.elements()->get_next(n)) {
		const def_entry_t *e = (const def_entry_t *)vdatalist_t::get_data(n);
		vfs_write(file, "\t", 1);
		vfs_write(file, e->name, strlen(e->name));
		vfs_write(file, ":\"", 2);
		write_quoted(file, e->value.get_text());
		vfs_write(file, "\"\n", 2);
	}
	children->write_to(file);
}

// Writes a text with a backslash before each backslash or quote.
static void write_quoted(void *file, const char *s)
{
	const char *p;
	while ((p = strchr(s, '\\')) || (p = strchr(s, '"'))) {
		vfs_write(file, s, p - s);
		vfs_write(file, "\\", 1);
		vfs_write(file, p, 1);
		s = p + 1;
	}
	if (*s)
		vfs_write(file, s, strlen(s));
}
