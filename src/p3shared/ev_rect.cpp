#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "ev_value.h"

unsigned int me_rect_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const rect_t *p;
	EV_FIND(const rect_t *, p);
	return v_snprintf(buf, size, "%f %f %f %f", p->l, p->t, p->r, p->b);
}

bool me_rect_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	rect_t *p;
	EV_FIND(rect_t *, p);
	if (sscanf(text, "%f %f %f %f", &p->l, &p->t, &p->r, &p->b) != 4)
		return false;
	EV_CHANGED();
	return true;
}

bool me_rect_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const rect_t *p;
	if (!def->orig)
		return true;
	EV_FIND(const rect_t *, p);
	return memcmp(p, def->orig, sizeof(rect_t)) != 0;
}

void me_rect_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	rect_t *p;
	EV_FIND(rect_t *, p);
	write(file, p, sizeof(rect_t));
}

void me_rect_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	rect_t *p;
	EV_FIND(rect_t *, p);
	read(file, p, sizeof(rect_t));
}
