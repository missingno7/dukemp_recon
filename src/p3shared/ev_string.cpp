#define P3_API __declspec(dllexport)
#include <malloc.h>
#include <new>
#include "p3/p3_containers.h"
#include "ev_value.h"

unsigned int me_string_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const char *p;
	EV_FIND(const char *, p);
	size = v_strncpy0(buf, p, size) - p;
	return size;
}

bool me_string_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	char *p;
	EV_FIND(char *, p);
	v_strncpy0(p, text, def->evalue_size);
	EV_CHANGED();
	return true;
}

void me_string_constr(void *obj, evalue_def_t *def, unsigned int idx, unsigned int num)
{
	char *p;
	EV_FIND_BASE(char *, p);
	num += idx;
	for (; idx < num; idx++)
		strcpy(p + idx * def->evalue_size, def->orig ? (const char *)def->orig : "");
}

bool me_string_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const char *p;
	if (!def->orig)
		return true;
	EV_FIND(const char *, p);
	return strcmp(p, (const char *)def->orig) != 0;
}

void me_string_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	char *p;
	EV_FIND(char *, p);
	unsigned int length = strlen(p);
	LIST_CHECK();
	unsigned short v = v_le16(length);
	write(file, &v, sizeof(v));
	write(file, p, length);
}

void me_string_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	char *p;
	EV_FIND(char *, p);
	unsigned short v;
	read(file, &v, sizeof(v));
	unsigned int length = v_le16(v);
	read(file, p, length);
	p[length] = '\0';
}

unsigned int me_dstring_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const dstring_t *p;
	EV_FIND(const dstring_t *, p);
	if (p->get_length() < --size)
		size = p->get_length();
	*(char *)v_mempcpy(buf, p->get_text(), size) = '\0';
	return size;
}

bool me_dstring_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	dstring_t *p;
	EV_FIND(dstring_t *, p);
	*p = text;
	EV_CHANGED();
	return true;
}

bool me_dstring_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const dstring_t *p;
	if (!def->orig)
		return true;
	EV_FIND(const dstring_t *, p);
	return strcmp(p->get_text(), (const char *)def->orig) != 0;
}

// The elements behind a pointer are raw memory; those in place have been constructed with their owner.
void me_dstring_constr(void *obj, evalue_def_t *def, unsigned int idx, unsigned int num)
{
	dstring_t *p;
	num += idx;
	if (def->type_flags & 2) {
		p = *(dstring_t **)((char *)obj + def->offs);
		for (; idx < num; idx++)
			new (p + idx) dstring_t(def->orig ? (const char *)def->orig : "");
	} else {
		p = (dstring_t *)((char *)obj + def->offs);
		for (; idx < num; idx++)
			p[idx] = def->orig ? (const char *)def->orig : "";
	}
}

void me_dstring_destr(void *obj, evalue_def_t *def, unsigned int idx, unsigned int num)
{
	if (def->type_flags & 2) {
		dstring_t *p = *(dstring_t **)((char *)obj + def->offs);
		num += idx;
		for (; idx < num; idx++)
			p[idx].~dstring_t();
	}
}

void me_dstring_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	dstring_t *p;
	EV_FIND(dstring_t *, p);
	unsigned short length = p->get_length();
	unsigned short v = v_le16(length);
	write(file, &v, sizeof(v));
	write(file, p->get_text(), length);
}

void me_dstring_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	dstring_t *p;
	EV_FIND(dstring_t *, p);
	unsigned short v;
	read(file, &v, sizeof(v));
	unsigned short length = v_le16(v);
	char *buf = (char *)_alloca(length + 1);
	read(file, buf, length);
	buf[length] = '\0';
	*p = buf;
	EV_CHANGED();
}
