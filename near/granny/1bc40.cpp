// granny 0x1bc40, bspline_motion.cpp: 792 bytes, 15 differ, agree 0.988; the same function as 0x1b970 with four values, GetWeights() there, the same cause
// About 900 generated spellings of case 3 (output form, split into helpers, order) stay at 15 bytes: the loads of Value and Result come two instructions too late.
// Four numbers per value.
static void EvaluateRotation(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result)
{
	switch (Degree) {
		case 0: {
			Result[0] = Value[0];
			Result[1] = Value[1];
			Result[2] = Value[2];
			Result[3] = Value[3];
			break;
		}
		case 1: {
			real32 K0 = Knot[-1];
			real32 B1 = (Time - K0) / (Knot[0] - K0);
			real32 B0 = 1.0f - B1;
			Result[0] = B0 * Value[-4] + B1 * Value[0];
			Result[1] = B0 * Value[-3] + B1 * Value[1];
			Result[2] = B0 * Value[-2] + B1 * Value[2];
			Result[3] = B0 * Value[-1] + B1 * Value[3];
			break;
		}
		case 2: {
			real32 K2 = Knot[0];
			real32 K1 = Knot[-1];
			real32 K0 = Knot[-2];
			real32 FromK1 = Time - K1;
			real32 A = FromK1 / (K2 - K1);
			real32 B = (Time - K0) / (K2 - K0);
			real32 C = FromK1 / (Knot[1] - K1);
			real32 Sum = B + A - B * A;
			real32 B2 = C * A;
			real32 B1 = Sum - B2;
			real32 B0 = 1.0f - Sum;
			Result[0] = B0 * Value[-8] + B1 * Value[-4] + B2 * Value[0];
			Result[1] = B0 * Value[-7] + B1 * Value[-3] + B2 * Value[1];
			Result[2] = B0 * Value[-6] + B1 * Value[-2] + B2 * Value[2];
			Result[3] = B0 * Value[-5] + B1 * Value[-1] + B2 * Value[3];
			break;
		}
		case 3: {
			real32 B0;
			real32 B1;
			real32 B2;
			real32 B3;
			GetWeights(Time, Knot[-3], Knot[-2], Knot[-1], Knot[0], Knot[1], Knot[2], B0, B1, B2, B3);
			Result[0] = ((B0 * Value[-12] + B1 * Value[-8]) + B2 * Value[-4]) + B3 * Value[0];
			Result[1] = ((B0 * Value[-11] + B1 * Value[-7]) + B2 * Value[-3]) + B3 * Value[1];
			Result[2] = ((B0 * Value[-10] + B1 * Value[-6]) + B2 * Value[-2]) + B3 * Value[2];
			Result[3] = ((B0 * Value[-9] + B1 * Value[-5]) + B2 * Value[-1]) + B3 * Value[3];
			break;
		}
	}
}
