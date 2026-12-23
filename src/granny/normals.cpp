// granny.dll 0x29d60-0x2b150, one function so far. File and function names are ours.
#include <math.h>
#include "granny/vector_types.h"

void Normalize(vector3 *Vector, uint32 Count)
{
	while (Count--) {
		real32 Scale = 1.0f / (real32)sqrt(Vector->E[0] * Vector->E[0] + Vector->E[1] * Vector->E[1] + Vector->E[2] * Vector->E[2]);
		Vector->E[0] *= Scale;
		Vector->E[1] *= Scale;
		Vector->E[2] *= Scale;
		++Vector;
	}
}
