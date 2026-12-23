// unit: src/p3shared/vmath.cpp
// replaces: void sincos(double angle, double *s, double *c)
// FSINCOS. The name is also one of the C library, so the port gives it C++ linkage of the engine by the overload on its own.
void sincos(double angle, double *s, double *c)
{
	*s = sin(angle);
	*c = cos(angle);
}
