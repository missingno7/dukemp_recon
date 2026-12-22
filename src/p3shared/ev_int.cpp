#define P3_API __declspec(dllexport)
#include "ev_value.h"

unsigned int me_int_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const int *p;
	EV_FIND(const int *, p);
	size = v_snprintf(buf, size, "%d", *p);
	return size;
}

bool me_int_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	int *p;
	EV_FIND(int *, p);
	*p = v_atoi(text);
	EV_CHANGED();
	return true;
}

bool me_int_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const int *p;
	if (!def->orig)
		return true;
	EV_FIND(const int *, p);
	return *p != *(const int *)def->orig;
}

void me_int_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	int *p;
	EV_FIND(int *, p);
	int v = v_le32(*p);
	write(file, &v, sizeof(int));
}

void me_int_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	int *p;
	EV_FIND(int *, p);
	int v;
	read(file, &v, sizeof(int));
	*p = v_le32(v);
}
