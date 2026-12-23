// Decals (0x1a980-0x1b10c). Every type has a list with the oldest decal first and a limit. File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <string.h>
#include "prism3d/decal.h"
#include "prism3d/new.h"
#include "prism3d/srv.h"
#include "p3/p3_hash.h"
#include "p3/p3_system.h"

P3_EXPORT colldesc_t *phys_ray_test(entity_proc_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *stop, tmatcher_t *coll);

#define DECAL_TYPES 255

static vptrlist_t *decals[DECAL_TYPES + 1];
static unsigned int max_counts[DECAL_TYPES + 1];
static vptrhash_t *decal_hash;  // key: world|script
static bmem_manager decal_mm;
static tmatcher_t decal_tm;
static int users;

P3_EXPORT void decal_api_request(int limit)
{
	if (users++)
		return;
	vptrlist_t::init_mm_only(16, &decal_mm);
	decal_hash = new vptrhash_t;
	for (unsigned char i = 0; i < DECAL_TYPES; i++) {
		decal_set_limit(i, limit > 0 ? limit : 0);
		decals[i] = 0;
	}
	decal_tm.reset_rules(false);
}

P3_EXPORT void decal_api_release()
{
	if (--users)
		return;
	decal_remove_all();
	for (unsigned char i = 0; i < DECAL_TYPES; i++) {
		if (decals[i]) {
			delete decals[i];
			decals[i] = 0;
		}
	}
	delete decal_hash;
	decal_hash = 0;
}

P3_EXPORT entity_t *decal_place(entity_proc_t *w, const vec3_t &from, const vec3_t &to, tmatcher_t *matcher, const char *script, void *params, bool fixed, float time)
{
	colldesc_t *cd = phys_ray_test(w, from, to, matcher, 0);

	if (cd)
		return decal_place_fast(w, cd, script, params, fixed);
	return 0;
}

P3_EXPORT entity_t *decal_place_single(entity_proc_t *w, const vec3_t &from, const vec3_t &to, object_e *e, const char *script, void *params, bool fixed)
{
	vec3_t pos;
	vec4_t plane;

	if (e->ray_collide(from, to, &pos, &plane, 0, 0)) {
		colldesc_t cd;
		cd.local_pos = pos;
		cd.plane = plane;
		cd.entity = e;
		cd.field_20.subm(to, from);
		cd.field_30 = 0;
		cd.material_idx = 0xffff;
		return decal_place_fast(w, &cd, script, params, fixed);
	}
	return 0;
}

P3_EXPORT entity_t *decal_place_fast(entity_proc_t *w, const colldesc_t *cd, const char *script, void *params, bool fixed)
{
	char key[64];
	decal_e *decal;
	unsigned char type;
	decal_e *first;

	v_snprintf(key, sizeof(key), "%d|%s", w->sid, script);
	decal = (decal_e *)decal_hash->find(key, strlen(key));
	if (!decal) {
		decal = (decal_e *)srv_spawn_script(w, script, 0);
		if (!decal)
			goto end;
		decal->refs++;
		decal->set_script(script);
		decal_hash->put(key, strlen(key), decal);
	}
	type = decal->type_class;
	first = 0;
	if (!decals[type])
		decals[type] = new vptrlist_t(&decal_mm);
	while (decals[type]->get_count() && decals[type]->get_count() >= max_counts[type]) {
		decal_e *d = (decal_e *)decals[type]->remove_first();
		if (d == first)
			break;
		if (!first)
			first = d;
		if (!d->remove(1))
			decals[type]->append(d);
	}
	decal->new_at(cd, params, fixed);
	decals[type]->append(decal);
end:
	return decal;
}

P3_EXPORT void decal_remove(tmatcher_t &matcher, entity_proc_t *w)
{
	const vptrlist_t::node_t *n;

	for (n = decal_hash->elements()->get_first(); n; n = n->next) {
		decal_e *decal = (decal_e *)n->ptr;

		if (w && decal->server != w)
			continue;
		if (matcher.validate(decal))
			decal->die();
	}
}

P3_EXPORT void decal_remove_from(tmatcher_t *matcher, entity_proc_t *w)
{
	const vptrlist_t::node_t *n;

	for (n = decal_hash->elements()->get_first(); n; n = n->next) {
		decal_e *decal = (decal_e *)n->ptr;

		if (w && decal->server != w)
			continue;
		unsigned char type = decal->type_class;
		int count = decal->remove_from(matcher);
		vptrlist_t::node_t *p = decals[type]->find_ptr_try(decal, 0);
		while (p && count--) {
			decals[type]->remove_pos(p);
			p = decals[type]->find_ptr_try(decal, 0);
		}
	}
}

P3_EXPORT bool decal_remove_single(entity_proc_t *w, decal_e *decal)
{
	const vptrlist_t::node_t *n;
	bool found = false;

	for (n = decal_hash->elements()->get_first(); n; n = n->next) {
		decal_e *d = (decal_e *)n->ptr;

		if (d->server == w && d == decal) {
			decal->die();
			found = true;
			break;
		}
	}
	return found;
}

P3_EXPORT void decal_unregister(decal_e *decal, bool forget)
{
	do {
		vptrlist_t *l = decals[decal->type_class];
		if (!l)
			break;
		vptrlist_t::node_t *n = l->find_ptr_try(decal, 0);
		if (!n)
			break;
		l->remove_pos(n);
	} while (1);
	if (forget && decal_hash->remove_ptr(decal))
		decal->refs--;
}

P3_EXPORT void decal_register(entity_proc_t *w, decal_e *decal, unsigned int count)
{
	char key[64];
	unsigned char type;

	v_snprintf0(key, sizeof(key), "%d|%s", w->sid, decal->get_script());
	if (!decal_hash->find(key, strlen(key))) {
		decal->refs++;
		decal_hash->put(key, strlen(key), decal);
	}
	type = decal->type_class;
	if (!decals[type])
		decals[type] = new vptrlist_t(&decal_mm);
	for (; count; count--)
		decals[type]->append(decal);
}

P3_EXPORT void decal_remove_all()
{
	const vptrlist_t::node_t *n;

	for (n = decal_hash->elements()->get_first(); n; n = n->next)
		((decal_e *)n->ptr)->die();
}

P3_EXPORT void decal_set_limit(unsigned char type, unsigned int limit)
{
	decal_e *first = 0;

	while (decals[type] && decals[type]->get_count() && decals[type]->get_count() >= max_counts[type]) {
		decal_e *d = (decal_e *)decals[type]->remove_first();
		if (d == first)
			break;
		if (!first)
			first = d;
		if (!d->remove(1))
			decals[type]->append(d);
	}
	max_counts[type] = limit;
}

P3_EXPORT unsigned int decal_get_limit(unsigned char type)
{
	return max_counts[type];
}

P3_EXPORT vptrlist_t *decal_get_list(unsigned char type)
{
	return decals[type];
}
