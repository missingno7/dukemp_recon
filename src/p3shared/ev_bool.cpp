#define P3_API __declspec(dllexport)
#include "ev_value.h"

unsigned int me_bool_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const bool *p;
	EV_FIND(const bool *, p);
	if (*p)
		size = v_stpncpy(buf, "true", size) - buf;
	else
		size = v_stpncpy(buf, "false", size) - buf;
	return size;
}

bool me_bool_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	bool *p = (bool *)((char *)obj + def->offs + idx * def->evalue_size);
	EV_FIND(bool *, p);
	if (!strcmp(text, "true"))
		*p = true;
	else if (!strcmp(text, "false"))
		*p = false;
	else if (!strcmp(text, "1"))
		*p = true;
	else if (!strcmp(text, "0"))
		*p = false;
	else if (!strcmp(text, "TRUE"))
		*p = true;
	else if (!strcmp(text, "FALSE"))
		*p = false;
	else
		return false;
	EV_CHANGED();
	return true;
}

bool me_bool_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const bool *p;
	if (!def->orig)
		return true;
	EV_FIND(const bool *, p);
	return *p != *(const bool *)def->orig;
}

void me_bool_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	bool *p;
	EV_FIND(bool *, p);
	write(file, p, sizeof(bool));
}

void me_bool_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	bool *p;
	EV_FIND(bool *, p);
	*p = false;
	read(file, p, sizeof(bool));
}
