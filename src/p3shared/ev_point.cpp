#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "ev_value.h"

// Returns 1 if the vectors differ. The result code is known only from its uses.
typedef int (__fastcall *vec3_cmp_t)(const float *, const float *);

inline bool vec3_differ(const vec3_t &a, const vec3_t &b) { return ((vec3_cmp_t)vec3_cmp)(a.dp(), b.dp()) == 1; }

unsigned int me_point_get(const void *obj, evalue_def_t *def, unsigned int idx, char *buf, unsigned int size)
{
	const vec3_t *p;
	EV_FIND(const vec3_t *, p);
	return v_snprintf(buf, size, "< %g %g %g >", (*p)[0], (*p)[1], (*p)[2]);
}

bool me_point_set(void *obj, evalue_def_t *def, unsigned int idx, const char *text)
{
	vec3_t *p;
	EV_FIND(vec3_t *, p);
	char open, close;
	if (sscanf(text, "%c %f %f %f %c", &open, &(*p)[0], &(*p)[1], &(*p)[2], &close) != 5 || open != '<' || close != '>')
		return false;
	EV_CHANGED();
	return true;
}

bool me_point_diff_orig(const void *obj, evalue_def_t *def, unsigned int idx)
{
	const vec3_t *p;
	if (!def->orig)
		return true;
	EV_FIND(const vec3_t *, p);
	return vec3_differ(*p, *(const vec3_t *)def->orig);
}

void me_point_bstore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *write)(void *, const void *, unsigned int))
{
	vec3_t *p;
	EV_FIND(vec3_t *, p);
	write(file, p, sizeof(vec3_t));
}

void me_point_brestore(void *obj, evalue_def_t *def, unsigned int idx, void *file, long (__cdecl *read)(void *, void *, unsigned int))
{
	vec3_t *p;
	EV_FIND(vec3_t *, p);
	read(file, p, sizeof(vec3_t));
}
