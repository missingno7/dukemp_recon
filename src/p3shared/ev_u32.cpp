#define P3_API __declspec(dllexport)
#include "ev_value.h"

unsigned int me_u32_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const unsigned long *p;
	EV_FIND(const unsigned long *, p);
	size = v_snprintf(buf, size, "%lu", *p);
	return size;
}

bool me_u32_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	unsigned long *p;
	EV_FIND(unsigned long *, p);
	if (sscanf(text, "%lu", p) != 1)
		return false;
	EV_CHANGED();
	return true;
}

bool me_u32_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const unsigned long *p;
	if (!def->orig)
		return true;
	EV_FIND(const unsigned long *, p);
	return *p != *(const unsigned long *)def->orig;
}

void me_u32_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	unsigned long *p;
	EV_FIND(unsigned long *, p);
	unsigned long v = v_le32(*p);
	write(file, &v, sizeof(unsigned long));
}

void me_u32_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	unsigned long *p;
	EV_FIND(unsigned long *, p);
	unsigned long v;
	read(file, &v, sizeof(unsigned long));
	*p = v_le32(v);
}
