// unit: src/p3shared/vmath.cpp
// replaces: void sincos(double angle, double *s, double *c)
// Port: the instruction FSINCOS. prelude.h gives the function another name.
void sincos(double angle, double *s, double *c)
{
	*s = sin(angle);
	*c = cos(angle);
}
