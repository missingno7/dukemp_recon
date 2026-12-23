// Position, rotation and scale/shear of a bone. A point goes through the scale first, then the rotation, then the position. All names are ours.
#ifndef GRANNY_TRANSFORM_H
#define GRANNY_TRANSFORM_H
#include "granny/vector_types.h"

matrix3 Multiply(matrix3 const &A, matrix3 const &B);

struct transform {                                               // 0x40 bytes
	vector3 Position;                                            // 0x00
	quaternion Rotation;                                         // 0x0c
	matrix3 Scale;                                               // 0x1c

	transform() : Position(Zero), Rotation(0.0f, 0.0f, 0.0f, 1.0f), Scale(Identity) {}
	transform(vector3 const &Position_, quaternion const &Rotation_, matrix3 const &Scale_) : Position(Position_), Rotation(Rotation_), Scale(Scale_) {}
	vector3 const &GetPosition() const { return Position; }
	void SetPosition(vector3 const &NewPosition) { Position = NewPosition; }
	quaternion const &GetRotation() const { return Rotation; }
	void SetRotation(quaternion const &NewRotation) { Rotation = NewRotation; }
	matrix3 const &GetScale() const { return Scale; }
	void Blend(real32 Weight, transform const &Other);           // 0x27650
	void Multiply(transform const &Other);                       // 0x278d0, first this one, then Other
	void Clear(uint32 Keep);                                     // 0x27cb0, bits 0-2: position, 3-5: rotation, 6-8: scale, one bit per axis
};

inline quaternion Conjugate(quaternion const &A)
{
	return quaternion(-A[0], -A[1], -A[2], A[3]);
}

inline transform Inverse(transform const &A)
{
	quaternion Rotation = Conjugate(A.GetRotation());
	matrix3 Matrix = ToMatrix(Rotation);
	matrix3 Scale = Multiply(Multiply(Transpose(Matrix), Inverse(A.GetScale())), Matrix);
	vector3 Position = Multiply(Matrix, Multiply(Scale, -A.GetPosition()));
	return transform(Position, Rotation, Scale);
}

// First B, then A.
inline transform Multiply(transform const &A, transform const &B)
{
	quaternion Rotation = Multiply(A.GetRotation(), B.GetRotation());
	matrix3 MatrixA = ToMatrix(A.GetRotation());
	matrix3 MatrixB = ToMatrix(B.GetRotation());
	matrix3 Scale = Multiply(Multiply(Multiply(Transpose(MatrixB), A.GetScale()), MatrixB), B.GetScale());
	vector3 Position = A.GetPosition() + Multiply(MatrixA, Multiply(A.GetScale(), B.GetPosition()));
	return transform(Position, Rotation, Scale);
}

// The same as one matrix: scale and rotation multiplied.
struct matrix_transform {                                        // 0x40 bytes
	quaternion Rotation;                                         // 0x00
	vector3 Position;                                            // 0x10
	matrix3 Matrix;                                              // 0x1c

	matrix_transform();                                          // 0x274a0
	quaternion const &GetRotation() const { return Rotation; }
	vector3 const &GetPosition() const { return Position; }
	matrix3 const &GetMatrix() const { return Matrix; }
	void ChangeBasis(matrix3 const &NewBasis, matrix3 const &InverseBasis)
	{
		Position = ::Multiply(NewBasis, Position);
		Matrix = ::Multiply(::Multiply(NewBasis, Matrix), InverseBasis);
	}
	void Multiply(matrix_transform const &Other);                // 0x274f0
};

void Convert(matrix_transform &To, transform const &From);       // 0x27df0

#endif
