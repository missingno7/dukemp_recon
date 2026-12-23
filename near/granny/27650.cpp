// granny 0x27650, transform.cpp: 631 bytes, 12 differ, agree 0.990; 30 attempts and an automatic search: only `add esp` and the first load after the call of operator+ are exchanged
inline quaternion operator*(real32 const &Scale, quaternion const &A)
{
	return A * Scale;
}

inline quaternion Blend(quaternion const &A, quaternion const &B, real32 Weight)
{
	real32 WeightA = 1.0f - Weight;
	real32 WeightB = Weight;
	real32 Cosine = Dot4(&A[0], &B[0]);
	real32 Sign = 1.0f;
	if (Cosine < 0.0f) {
		Sign = -1.0f;
		Cosine = -Cosine;
	}
	if (1.0f - Cosine > 0.0001f) {
		real32 Angle = (real32)acos(Cosine);
		real32 Scale = 1.0f / (real32)sin(Angle);
		WeightA = (real32)sin(Angle * WeightA) * Scale * Sign;
		WeightB = (real32)sin(Angle * WeightB) * Scale;
	} else {
		WeightA = Sign * WeightA;
	}
	return WeightA * A + WeightB * B;
}

inline void Mix(real32 const &Rest, real32 &A, real32 const &Weight, real32 const &B)
{
	A = Rest * A + Weight * B;
}

void transform::Blend(real32 Weight, transform const &Other)
{
	real32 Rest = 1.0f - Weight;
	Position = Rest * Position + Weight * Other.Position;
	Rotation = ::Blend(Rotation, Other.Rotation, Weight);
	Mix(Rest, Scale[0][0], Weight, Other.Scale[0][0]);
	Mix(Rest, Scale[0][1], Weight, Other.Scale[0][1]);
	Mix(Rest, Scale[0][2], Weight, Other.Scale[0][2]);
	Mix(Rest, Scale[1][0], Weight, Other.Scale[1][0]);
	Mix(Rest, Scale[1][1], Weight, Other.Scale[1][1]);
	Mix(Rest, Scale[1][2], Weight, Other.Scale[1][2]);
	Mix(Rest, Scale[2][0], Weight, Other.Scale[2][0]);
	Mix(Rest, Scale[2][1], Weight, Other.Scale[2][1]);
	Mix(Rest, Scale[2][2], Weight, Other.Scale[2][2]);
	NormalizeFast(Rotation);
}
