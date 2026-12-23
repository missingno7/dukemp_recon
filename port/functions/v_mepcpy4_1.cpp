// unit: src/p3shared/vstring.cpp
// replaces: void *v_mepcpy4_1(void *d, unsigned int pitch, const void *s, unsigned int n)
// As v_mepcpy4_2 below it in the unit, with one value per step.
void *v_mepcpy4_1(void *d, unsigned int pitch, const void *s, unsigned int n)
{
	char *p = (char *)d;
	const int *q = (const int *)s;
	for (; n; n--, p += pitch)
		*(int *)p = *q++;
	return p;
}
