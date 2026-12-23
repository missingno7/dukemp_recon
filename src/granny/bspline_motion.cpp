// granny.dll 0x1b4d0-0x1cc80, classes cas::bspline_motion_handler and cas::bspline_motion. The file name is inferred from the classes (RTTI).
#include "granny/motion.h"
#include "granny/change_basis.h"
#include "granny/vector_types.h"

namespace cas {

motion_handler *bspline_motion_handler::Find(uint32 Kind) { return Kind == 1 ? this : 0; }

motion *bspline_motion_handler::Open(uint32 Kind, uint32 Size, void const *Data)
{
	motion *Result = 0;
	if (Find(Kind)) {
		Result = new bspline_motion(Size, Data);
	}
	return Result;
}

bspline_motion_handler::bspline_motion_handler() {}

bspline_motion_handler::~bspline_motion_handler() {}

real32 bspline_motion::GetDuration()
{
	real32 Result = 0.0f;
	if (Knots[0].GetCount() > 0) {
		Result = Knots[0][Knots[0].GetCount() - 3];
	}
	return Result;
}

// The three functions compute one point of a curve from Degree + 1 values. Knot is the first knot not before Time.
void EvaluatePosition(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result);
void EvaluateRotation(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result);
void EvaluateScale(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result);

inline uint32 FindKnot(array<real32> const &Knots, real64 Time)
{
	uint32 Index = 3;
	uint32 End = Knots.GetCount() - 3;
	while (Index < End && Knots[Index] < Time) {
		++Index;
	}
	return Index;
}

bool bspline_motion::Sample(real64 Time, bool Loop, transform &Result)
{
	bool Found = false;
	array<real32> const &KnotsOfPositions = Knots[PositionKnots];
	if (KnotsOfPositions.GetCount()) {
		uint32 Index = FindKnot(KnotsOfPositions, Time);
		EvaluatePosition(PositionDegree, (real32)Time, &KnotsOfPositions[Index], &Positions[Index * 3], &Result.Position[0]);
		Found = true;
	}
	array<real32> const &KnotsOfRotations = Knots[RotationKnots];
	if (KnotsOfRotations.GetCount()) {
		uint32 Index = FindKnot(KnotsOfRotations, Time);
		EvaluateRotation(RotationDegree, (real32)Time, &KnotsOfRotations[Index], &Rotations[Index * 4], &Result.Rotation[0]);
		NormalizeFast(Result.Rotation);
		Found = true;
	}
	array<real32> const &KnotsOfScales = Knots[ScaleKnots];
	if (KnotsOfScales.GetCount()) {
		uint32 Index = FindKnot(KnotsOfScales, Time);
		EvaluateScale(ScaleDegree, (real32)Time, &KnotsOfScales[Index], &Scales[Index * 9], Result.Scale[0]);
		Found = true;
	}
	return Found;
}

// The weights of the four values of a cubic piece.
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
// Near: 15 of 712 bytes. In case 3 the loads of Value and Result come two instructions too late.
void EvaluatePosition(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result)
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

// Four numbers per value.
// Near: 15 of 792 bytes. In case 3 the loads of Value and Result come two instructions too late.
void EvaluateRotation(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result)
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

// Nine numbers per value.
// Near: 15 of 1192 bytes. In case 3 the loads of Value and Result come two instructions too late.
void EvaluateScale(uint32 Degree, real32 Time, real32 const *Knot, real32 const *Value, real32 *Result)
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

inline void Negate(real32 *Rotation)
{
	Rotation[0] = -Rotation[0];
	Rotation[1] = -Rotation[1];
	Rotation[2] = -Rotation[2];
	Rotation[3] = -Rotation[3];
}

// Turns a rotation around if it is on the other side of the sphere than the one before.
void bspline_motion::ChangeBasis(real32 const *Move, real32 const *Matrix)
{
	uint32 Index;
	matrix3 InverseMatrix = Inverse(matrix3(Matrix));
	for (Index = 0; Index < Positions.GetCount(); Index += 3) {
		ChangePositionBasis(Move, Matrix, &Positions[Index]);
	}
	quaternion Last(0.0f, 0.0f, 0.0f, 0.0f);
	for (Index = 0; Index < Rotations.GetCount(); Index += 4) {
		ChangeRotationBasis(Matrix, InverseMatrix[0], &Rotations[Index]);
		if (((Last[0] * Rotations[Index] + Last[3] * Rotations[Index + 3]) + Last[2] * Rotations[Index + 2]) + Last[1] * Rotations[Index + 1] < 0.0f) {
			Negate(&Rotations[Index]);
		}
		Last[0] = Rotations[Index];
		Last[1] = Rotations[Index + 1];
		Last[2] = Rotations[Index + 2];
		Last[3] = Rotations[Index + 3];
	}
	for (Index = 0; Index < Scales.GetCount(); Index += 9) {
		ChangeScaleBasis(Matrix, InverseMatrix[0], &Scales[Index]);
	}
}

bspline_motion::bspline_motion(uint32 Size, void const *Data)
{
	bspline_motion_data const *Head = (bspline_motion_data const *)Data;
	Data = Head + 1;
	PositionDegree = Head->PositionDegree;
	RotationDegree = Head->RotationDegree;
	ScaleDegree = Head->ScaleDegree;
	PositionKnots = Head->PositionKnots;
	RotationKnots = Head->RotationKnots;
	ScaleKnots = Head->ScaleKnots;
	for (uint32 Row = 0; Row < 3; ++Row) {
		uint32 Count = Head->KnotCount[Row];
		if (Count) {
			Knots[Row].Allocate(Count + 5);
			MemoryCopy(&Knots[Row][3], Data, Head->KnotCount[Row] * sizeof(real32));
			Knots[Row][2] = Knots[Row][3] - 1.0f;
			Knots[Row][1] = Knots[Row][2] - 1.0f;
			Knots[Row][0] = Knots[Row][1] - 1.0f;
			Knots[Row][Count + 4] = Knots[Row][Count + 3] = Knots[Row][Count + 2];
		}
		Data = (real32 const *)Data + Count;
	}
	uint32 PositionCount = Head->KnotCount[PositionKnots];
	if (PositionCount) {
		Positions.Allocate(Knots[PositionKnots].GetCount() * 3);
		MemoryCopy(&Positions[9], Data, PositionCount * 3 * sizeof(real32));
		Positions[0] = Positions[3] = Positions[6] = Positions[9];
		Positions[1] = Positions[4] = Positions[7] = Positions[10];
		Positions[2] = Positions[5] = Positions[8] = Positions[11];
		Positions[PositionCount * 3 + 12] = Positions[PositionCount * 3 + 9] = Positions[PositionCount * 3 + 6];
		Positions[PositionCount * 3 + 13] = Positions[PositionCount * 3 + 10] = Positions[PositionCount * 3 + 7];
		Positions[PositionCount * 3 + 14] = Positions[PositionCount * 3 + 11] = Positions[PositionCount * 3 + 8];
	}
	Data = (real32 const *)Data + PositionCount * 3;
	uint32 RotationCount = Head->KnotCount[RotationKnots];
	if (RotationCount) {
		Rotations.Allocate(Knots[RotationKnots].GetCount() * 4);
		MemoryCopy(&Rotations[12], Data, RotationCount * 4 * sizeof(real32));
		Rotations[0] = Rotations[4] = Rotations[8] = Rotations[12];
		Rotations[1] = Rotations[5] = Rotations[9] = Rotations[13];
		Rotations[2] = Rotations[6] = Rotations[10] = Rotations[14];
		Rotations[3] = Rotations[7] = Rotations[11] = Rotations[15];
		Rotations[RotationCount * 4 + 16] = Rotations[RotationCount * 4 + 12] = Rotations[RotationCount * 4 + 8];
		Rotations[RotationCount * 4 + 17] = Rotations[RotationCount * 4 + 13] = Rotations[RotationCount * 4 + 9];
		Rotations[RotationCount * 4 + 18] = Rotations[RotationCount * 4 + 14] = Rotations[RotationCount * 4 + 10];
		Rotations[RotationCount * 4 + 19] = Rotations[RotationCount * 4 + 15] = Rotations[RotationCount * 4 + 11];
	}
	Data = (real32 const *)Data + RotationCount * 4;
	uint32 ScaleCount = Head->KnotCount[ScaleKnots];
	if (ScaleCount) {
		Scales.Allocate(Knots[ScaleKnots].GetCount() * 9);
		MemoryCopy(&Scales[27], Data, ScaleCount * 9 * sizeof(real32));
		Scales[0] = Scales[9] = Scales[18] = Scales[27];
		Scales[1] = Scales[10] = Scales[19] = Scales[28];
		Scales[2] = Scales[11] = Scales[20] = Scales[29];
		Scales[3] = Scales[12] = Scales[21] = Scales[30];
		Scales[4] = Scales[13] = Scales[22] = Scales[31];
		Scales[5] = Scales[14] = Scales[23] = Scales[32];
		Scales[6] = Scales[15] = Scales[24] = Scales[33];
		Scales[7] = Scales[16] = Scales[25] = Scales[34];
		Scales[8] = Scales[17] = Scales[26] = Scales[35];
		Scales[ScaleCount * 9 + 36] = Scales[ScaleCount * 9 + 27] = Scales[ScaleCount * 9 + 18];
		Scales[ScaleCount * 9 + 37] = Scales[ScaleCount * 9 + 28] = Scales[ScaleCount * 9 + 19];
		Scales[ScaleCount * 9 + 38] = Scales[ScaleCount * 9 + 29] = Scales[ScaleCount * 9 + 20];
		Scales[ScaleCount * 9 + 39] = Scales[ScaleCount * 9 + 30] = Scales[ScaleCount * 9 + 21];
		Scales[ScaleCount * 9 + 40] = Scales[ScaleCount * 9 + 31] = Scales[ScaleCount * 9 + 22];
		Scales[ScaleCount * 9 + 41] = Scales[ScaleCount * 9 + 32] = Scales[ScaleCount * 9 + 23];
		Scales[ScaleCount * 9 + 42] = Scales[ScaleCount * 9 + 33] = Scales[ScaleCount * 9 + 24];
		Scales[ScaleCount * 9 + 43] = Scales[ScaleCount * 9 + 34] = Scales[ScaleCount * 9 + 25];
		Scales[ScaleCount * 9 + 44] = Scales[ScaleCount * 9 + 35] = Scales[ScaleCount * 9 + 26];
	}
}

bspline_motion::~bspline_motion() {}

}
