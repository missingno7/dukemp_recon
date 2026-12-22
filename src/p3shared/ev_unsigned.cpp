#define P3_API __declspec(dllexport)
#include "ev_value.h"

unsigned int me_unsigned_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const unsigned int *p;
	EV_FIND(const unsigned int *, p);
	size = v_snprintf(buf, size, "%u", *p);
	return size;
}

bool me_unsigned_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	unsigned int *p;
	EV_FIND(unsigned int *, p);
	if (sscanf(text, "%u", p) != 1)
		return false;
	EV_CHANGED();
	return true;
}

bool me_unsigned_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const unsigned int *p;
	if (!def->orig)
		return true;
	EV_FIND(const unsigned int *, p);
	return *p != *(const unsigned int *)def->orig;
}

void me_unsigned_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	unsigned int *p;
	EV_FIND(unsigned int *, p);
	unsigned int v = v_le32(*p);
	write(file, &v, sizeof(unsigned int));
}

void me_unsigned_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	unsigned int *p;
	EV_FIND(unsigned int *, p);
	unsigned int v;
	read(file, &v, sizeof(unsigned int));
	*p = v_le32(v);
}
