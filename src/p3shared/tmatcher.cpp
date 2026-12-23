// Entity type filter: an ordered list of type rules and a list of single entities.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#define P3_API __declspec(dllexport)
#include "p3/p3_entity.h"

enum { MATCH_SUBSET, MATCH_SUPERSET, MATCH_ANY, MATCH_NONE };  // inferred from the names of the accept_/deny_ functions

struct type_rule_t {  // inferred
	unsigned int type;
	unsigned int type_user;
	bool rc;
	int mode;
};

struct ptr_rule_t {  // inferred
	entity_base_t *ptr;
	bool rc;
};

static bmem_manager type_mm;
static bmem_manager tmatcher_ptr_mm;
static bool mm_ready;

#define INIT_MM() \
	if (!mm_ready) { \
		vdatalist_t::init_mm_only(sizeof(type_rule_t), 8, &type_mm); \
		vdatalist_t::init_mm_only(sizeof(ptr_rule_t), 8, &tmatcher_ptr_mm); \
		mm_ready = true; \
	} \
	list.init_mm(&type_mm); \
	ptrs.init_mm(&tmatcher_ptr_mm)

tmatcher_t::tmatcher_t()
{
	unmatched_rc = true;
	INIT_MM();
}

tmatcher_t::tmatcher_t(const tmatcher_t *m)
{
	unmatched_rc = true;
	INIT_MM();
	inherit(m);
}

tmatcher_t::~tmatcher_t()
{
	reset_rules(true);
}

void tmatcher_t::reset_rules(bool rc)
{
	unmatched_rc = rc;
	reset_types();
	reset_ptrs();
}

int tmatcher_t::reset_rules(unsigned int type, unsigned int type_user)
{
	int removed = 0;
	vdatalist_t::node_t *n = list.get_first();
	while (n) {
		type_rule_t *r = (type_rule_t *)vdatalist_t::get_data(n);
		if (r->type == type && (!type_user || r->type_user == type_user)) {
			vdatalist_t::node_t *old = n;
			n = list.get_next(n);
			list.remove_pos(old);
			removed++;
		} else
			n = list.get_next(n);
	}
	return removed;
}

void tmatcher_t::reset_types()
{
	list.remove_all();
}

void tmatcher_t::reset_ptrs()
{
	ptrs.remove_all();
}

void tmatcher_t::add_rule(unsigned int type, unsigned int type_user, bool rc, int mode, bool last)
{
	vdatalist_t::node_t *n;
	if (last)
		n = list.append();
	else
		n = list.insert();
	type_rule_t *r = (type_rule_t *)vdatalist_t::get_data(n);
	r->type = type;
	r->type_user = type_user;
	r->rc = rc;
	r->mode = mode;
}

void tmatcher_t::accept_subset(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, true, MATCH_SUBSET, last);
}

void tmatcher_t::accept_superset(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, true, MATCH_SUPERSET, last);
}

void tmatcher_t::accept_any(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, true, MATCH_ANY, last);
}

void tmatcher_t::accept_none(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, true, MATCH_NONE, last);
}

void tmatcher_t::deny_subset(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, false, MATCH_SUBSET, last);
}

void tmatcher_t::deny_superset(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, false, MATCH_SUPERSET, last);
}

void tmatcher_t::deny_any(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, false, MATCH_ANY, last);
}

void tmatcher_t::deny_none(unsigned int type, unsigned int type_user, bool last)
{
	add_rule(type, type_user, false, MATCH_NONE, last);
}

void tmatcher_t::accept_ptr(entity_base_t *e)
{
	vdatalist_t::node_t *n = ptrs.append();
	ptr_rule_t *r = (ptr_rule_t *)vdatalist_t::get_data(n);
	r->ptr = e;
	r->rc = true;
}

void tmatcher_t::deny_ptr(entity_base_t *e)
{
	vdatalist_t::node_t *n = ptrs.append();
	ptr_rule_t *r = (ptr_rule_t *)vdatalist_t::get_data(n);
	r->ptr = e;
	r->rc = false;
}

void tmatcher_t::reset_ptr(entity_base_t *e)
{
	bool again = true;
	while (ptrs.get_count() && again) {
		again = false;
		for (vdatalist_t::node_t *n = ptrs.get_first(); n; n = ptrs.get_next(n)) {
			ptr_rule_t *r = (ptr_rule_t *)vdatalist_t::get_data(n);
			if (r->ptr == e) {
				ptrs.remove_pos(n);
				again = true;
				break;
			}
		}
	}
}

void tmatcher_t::inherit(const tmatcher_t *m)
{
	reset_rules(m->unmatched_rc);
	inherit_types(m);
	inherit_ptrs(m);
}

void tmatcher_t::inherit_types(const tmatcher_t *m)
{
	for (const vdatalist_t::node_t *n = m->list.get_first(); n; n = m->list.get_next(n))
		memcpy(vdatalist_t::get_data(list.append()), vdatalist_t::get_data(n), sizeof(type_rule_t));
}

void tmatcher_t::inherit_ptrs(const tmatcher_t *m)
{
	for (const vdatalist_t::node_t *n = m->ptrs.get_first(); n; n = m->ptrs.get_next(n))
		memcpy(vdatalist_t::get_data(ptrs.append()), vdatalist_t::get_data(n), sizeof(ptr_rule_t));
}

bool tmatcher_t::validate(entity_base_t *e)
{
	vdatalist_t::node_t *n;
	for (n = ptrs.get_first(); n; n = ptrs.get_next(n)) {
		ptr_rule_t *r = (ptr_rule_t *)vdatalist_t::get_data(n);
		if (r->ptr == e)
			return r->rc;
	}
	for (n = list.get_first(); n; n = list.get_next(n)) {
		type_rule_t *r = (type_rule_t *)vdatalist_t::get_data(n);
		if ((r->type & e->type) == r->type) {
			if (!r->type_user)
				return r->rc;
			if (e->type_user) {
				switch (r->mode) {
				case MATCH_SUBSET:
					if ((r->type_user & e->type_user) == e->type_user)
						return r->rc;
					break;
				case MATCH_SUPERSET:
					if ((r->type_user & e->type_user) == r->type_user)
						return r->rc;
					break;
				case MATCH_ANY:
					if (r->type_user & e->type_user)
						return r->rc;
					break;
				case MATCH_NONE:
					if (!(r->type_user & e->type_user))
						return r->rc;
					break;
				}
			}
		}
	}
	return unmatched_rc;
}
