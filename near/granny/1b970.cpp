// granny 0x1b970, bspline_motion.cpp: 712 bytes, 15 differ, agree 0.986; about 110 attempts and 2 automatic searches: with the weights of case 3 from an inline helper only one load of Result comes two instructions late
// About 900 generated spellings of case 3 (output form, split into helpers, order) stay at 15 bytes: the loads of Value and Result come two instructions too late.
inline void GetWeights(real32 Time, real32 K0, real32 K1, real32 K2, real32 K3, real32 K4, real32 K5, real32 &B0, real32 &B1, real32 &B2, real32 &B3)
{
	real32 FromK2 = Time - K2;
	real32 FromK1 = Time - K1;
	real32 A = FromK2 / (K3 - K2);
	real32 B = FromK1 / (K3 - K1);
	real32 C = FromK2 / (K4 - K2);
	real32 D = (Time - K0) / (K3 - K0);
	real32 E = FromK1 / (K4 - K1);
	real32 F = FromK2 / (K5 - K2);
	real32 G = (1.0f - B) * (1.0f - A);
	real32 H0 = (1.0f - A) * B;
	real32 H1 = (1.0f - C) * A;
	real32 I = C * A;
	B0 = (1.0f - D) * G;
	B1 = (1.0f - E) * (H0 + H1) + G * D;
	B2 = (1.0f - F) * I + (H0 + H1) * E;
	B3 = I * F;
}

// Three numbers per value.
static void EvaluatePosition(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result)
{
	switch (Degree) {
		case 0: {
			Result[0] = Value[0];
			Result[1] = Value[1];
			Result[2] = Value[2];
			break;
		}
		case 1: {
			real32 K0 = Knot[-1];
			real32 B1 = (Time - K0) / (Knot[0] - K0);
			real32 B0 = 1.0f - B1;
			Result[0] = B0 * Value[-3] + B1 * Value[0];
			Result[1] = B0 * Value[-2] + B1 * Value[1];
			Result[2] = B0 * Value[-1] + B1 * Value[2];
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
			Result[0] = B0 * Value[-6] + B1 * Value[-3] + B2 * Value[0];
			Result[1] = B0 * Value[-5] + B1 * Value[-2] + B2 * Value[1];
			Result[2] = B0 * Value[-4] + B1 * Value[-1] + B2 * Value[2];
			break;
		}
		case 3: {
			real32 B0;
			real32 B1;
			real32 B2;
			real32 B3;
			GetWeights(Time, Knot[-3], Knot[-2], Knot[-1], Knot[0], Knot[1], Knot[2], B0, B1, B2, B3);
			Result[0] = ((B0 * Value[-9] + B1 * Value[-6]) + B2 * Value[-3]) + B3 * Value[0];
			Result[1] = ((B0 * Value[-8] + B1 * Value[-5]) + B2 * Value[-2]) + B3 * Value[1];
			Result[2] = ((B0 * Value[-7] + B1 * Value[-4]) + B2 * Value[-1]) + B3 * Value[2];
			break;
		}
	}
}
