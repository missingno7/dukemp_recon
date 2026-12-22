#define P3_API __declspec(dllexport)
#include "ev_value.h"

unsigned int me_real_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const float *p;
	EV_FIND(const float *, p);
	size = v_snprintf(buf, size, "%.3f", *p);
	return size;
}

bool me_real_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	float *p;
	EV_FIND(float *, p);
	*p = v_atof(text);
	EV_CHANGED();
	return true;
}

bool me_real_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const float *p;
	if (!def->orig)
		return true;
	EV_FIND(const float *, p);
	return *p != *(const float *)def->orig;
}

void me_real_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	float *p;
	EV_FIND(float *, p);
	write(file, p, sizeof(float));
}

void me_real_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	float *p;
	EV_FIND(float *, p);
	read(file, p, sizeof(float));
}
