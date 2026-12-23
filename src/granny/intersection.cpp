// granny.dll 0x30f90-0x31400: a ray against a triangle. File and function names are ours.
#include "granny/vector_types.h"

static real32 const Tolerance = 0.00001f;

bool IntersectTriangle(vector3 const &Origin, vector3 const &Direction, vector3 const &A, vector3 const &B, vector3 const &C, real32 &T, real32 &U, real32 &V)
{
	bool Result = false;
	vector3 Edge1 = B - A;
	vector3 Edge2 = C - A;
	vector3 P = Cross(Direction, Edge2);
	real32 Determinant = Dot(Edge1, P);
	if (Determinant > Tolerance || Determinant < -Tolerance) {
		real32 Inverse = 1.0f / Determinant;
		vector3 S = Origin - A;
		U = Dot(S, P) * Inverse;
		if (U > 0.0f && U < 1.0f) {
			vector3 Q = Cross(S, Edge1);
			V = Dot(Direction, Q) * Inverse;
			if (V > 0.0f && V + U < 1.0f) {
				Result = true;
				T = Dot(Q, Edge2) * Inverse;
			}
		}
	}
	return Result;
}
