// granny 0x1bf60, bspline_motion.cpp: 1192 bytes, 15 differ, agree 0.992; the same function as 0x1b970 with nine values, GetWeights() there, the same cause
// About 900 generated spellings of case 3 (output form, split into helpers, order) stay at 15 bytes: the loads of Value and Result come two instructions too late.
// Nine numbers per value.
static void EvaluateScale(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result)
{
	switch (Degree) {
		case 0: {
			Result[0] = Value[0];
			Result[1] = Value[1];
			Result[2] = Value[2];
			Result[3] = Value[3];
			Result[4] = Value[4];
			Result[5] = Value[5];
			Result[6] = Value[6];
			Result[7] = Value[7];
			Result[8] = Value[8];
			break;
		}
		case 1: {
			real32 K0 = Knot[-1];
			real32 B1 = (Time - K0) / (Knot[0] - K0);
			real32 B0 = 1.0f - B1;
			Result[0] = B0 * Value[-9] + B1 * Value[0];
			Result[1] = B0 * Value[-8] + B1 * Value[1];
			Result[2] = B0 * Value[-7] + B1 * Value[2];
			Result[3] = B0 * Value[-6] + B1 * Value[3];
			Result[4] = B0 * Value[-5] + B1 * Value[4];
			Result[5] = B0 * Value[-4] + B1 * Value[5];
			Result[6] = B0 * Value[-3] + B1 * Value[6];
			Result[7] = B0 * Value[-2] + B1 * Value[7];
			Result[8] = B0 * Value[-1] + B1 * Value[8];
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
			Result[0] = B0 * Value[-18] + B1 * Value[-9] + B2 * Value[0];
			Result[1] = B0 * Value[-17] + B1 * Value[-8] + B2 * Value[1];
			Result[2] = B0 * Value[-16] + B1 * Value[-7] + B2 * Value[2];
			Result[3] = B0 * Value[-15] + B1 * Value[-6] + B2 * Value[3];
			Result[4] = B0 * Value[-14] + B1 * Value[-5] + B2 * Value[4];
			Result[5] = B0 * Value[-13] + B1 * Value[-4] + B2 * Value[5];
			Result[6] = B0 * Value[-12] + B1 * Value[-3] + B2 * Value[6];
			Result[7] = B0 * Value[-11] + B1 * Value[-2] + B2 * Value[7];
			Result[8] = B0 * Value[-10] + B1 * Value[-1] + B2 * Value[8];
			break;
		}
		case 3: {
			real32 B0;
			real32 B1;
			real32 B2;
			real32 B3;
			GetWeights(Time, Knot[-3], Knot[-2], Knot[-1], Knot[0], Knot[1], Knot[2], B0, B1, B2, B3);
			Result[0] = ((B0 * Value[-27] + B1 * Value[-18]) + B2 * Value[-9]) + B3 * Value[0];
			Result[1] = ((B0 * Value[-26] + B1 * Value[-17]) + B2 * Value[-8]) + B3 * Value[1];
			Result[2] = ((B0 * Value[-25] + B1 * Value[-16]) + B2 * Value[-7]) + B3 * Value[2];
			Result[3] = ((B0 * Value[-24] + B1 * Value[-15]) + B2 * Value[-6]) + B3 * Value[3];
			Result[4] = ((B0 * Value[-23] + B1 * Value[-14]) + B2 * Value[-5]) + B3 * Value[4];
			Result[5] = ((B0 * Value[-22] + B1 * Value[-13]) + B2 * Value[-4]) + B3 * Value[5];
			Result[6] = ((B0 * Value[-21] + B1 * Value[-12]) + B2 * Value[-3]) + B3 * Value[6];
			Result[7] = ((B0 * Value[-20] + B1 * Value[-11]) + B2 * Value[-2]) + B3 * Value[7];
			Result[8] = ((B0 * Value[-19] + B1 * Value[-10]) + B2 * Value[-1]) + B3 * Value[8];
			break;
		}
	}
}
