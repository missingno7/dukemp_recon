// Entity properties: accessors common to all kinds.
#define P3_API __declspec(dllexport)
#include "p3/p3_containers.h"
#include "p3/if_mm.h"
#include "ev_value.h"

void evaluedef_update(evalue_def_t *def)
{
	def->name_hash = v_strhash(def->name);
	def->type_flags |= 4;
}

void me_gen_remove(void *obj, evalue_def_t *def, unsigned int idx, unsigned int num)
{
	LIST_CHECK();
	unsigned int *count = (unsigned int *)((char *)obj + def->offs_table_size);
	LIST_CHECK();
	char *base;
	EV_FIND_BASE(char *, base);
	def->destr(obj, def, idx, num);
	*count -= num;
	char *p = base + idx * def->evalue_size;
	if (num)
		memmove(p, p + num * def->evalue_size, (*count - idx) * def->evalue_size);
}

bool me_gen_insert(void *obj, evalue_def_t *def, unsigned int idx, unsigned int num)
{
	LIST_CHECK();
	unsigned int *count = (unsigned int *)((char *)obj + def->offs_table_size);
	if (def->type_flags & 2) {
		if (((*count - 1) & ~(def->max_table_size - 1)) != ((*count + num - 1) & ~(def->max_table_size - 1)))
			def->realloc(obj, def, (*count + num + def->max_table_size - 1) & ~(def->max_table_size - 1));
	} else if (*count + num > def->max_table_size)
		return false;
	char *base;
	EV_FIND_BASE(char *, base);
	char *p = base + idx * def->evalue_size;
	if (num)
		memmove(p + num * def->evalue_size, p, (*count - idx) * def->evalue_size);
	*count += num;
	def->constr(obj, def, idx, num);
	return true;
}

void me_gen_realloc(void *obj, evalue_def_t *def, unsigned int num)
{
	LIST_CHECK();
	void **p = (void **)((char *)obj + def->offs);
	*p = mem_sys_realloc(*p, num * def->evalue_size);
}

bool me_gen_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	if (!def->orig)
		return true;
	const char *p;
	if (def->type_flags & 2)
		p = *(const char **)((const char *)obj + def->offs) + idx * def->evalue_size;
	else
		p = (const char *)obj + def->offs + idx * def->evalue_size;
	return memcmp(p, def->orig, def->evalue_size) != 0;
}

bool me_gen_diff_orig_tautol(const void *, evalue_def_t *, unsigned int)
{
	return true;
}

void me_gen_constr(void *obj, evalue_def_t *def, unsigned int idx, unsigned int num)
{
	char *p;
	EV_FIND_BASE(char *, p);
	num += idx;
	for (; idx < num; idx++)
		if (def->orig)
			memcpy(p + idx * def->evalue_size, def->orig, def->evalue_size);
		else
			memset(p + idx * def->evalue_size, 0, def->evalue_size);
}

void me_gen_destr(void *, evalue_def_t *, unsigned int, unsigned int)
{
}

void me_gen_bstore(void *, evalue_def_t *, void *, long (__cdecl *)(void *, const void *, unsigned int))
{
}

void me_gen_brestore(void *, evalue_def_t *, void *, long (__cdecl *)(void *, void *, unsigned int))
{
}

void me_invalid_call()
{
	LIST_CHECK();
}
