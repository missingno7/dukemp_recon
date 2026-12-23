// Position, rotation and scale/shear of a bone. A point goes through the scale first, then the rotation, then the position. All names are ours.
#ifndef GRANNY_TRANSFORM_H
#define GRANNY_TRANSFORM_H
#include "granny/vector_types.h"

template <class T> struct ttransform {                           // 0x40 bytes
	tvector3<T> Position;                                        // 0x00
	tquaternion<T> Rotation;                                     // 0x0c
	tmatrix3<T> Scale;                                           // 0x1c

	ttransform();                                                // 0x1fa90
	ttransform(tvector3<T> const &Position_, tquaternion<T> const &Rotation_, tmatrix3<T> const &Scale_); // 0x2d160
	tvector3<T> const &GetPosition() const { return Position; }
	void SetPosition(tvector3<T> const &NewPosition) { Position = NewPosition; }
	tquaternion<T> const &GetRotation() const { return Rotation; }
	void SetRotation(tquaternion<T> const &NewRotation) { Rotation = NewRotation; }
	tmatrix3<T> const &GetScale() const { return Scale; }
	void Blend(T Weight, ttransform const &Other);               // 0x27650
	void Multiply(ttransform const &Other);                      // 0x278d0, first this one, then Other
	void Clear(uint32 Keep);                                     // 0x27cb0, bits 0-2: position, 3-5: rotation, 6-8: scale, one bit per axis
};

typedef ttransform<real32> transform;

template <class T> inline ttransform<T>::ttransform() : Position(Zero), Rotation(0.0f, 0.0f, 0.0f, 1.0f), Scale(Identity) {}

template <class T> inline ttransform<T>::ttransform(tvector3<T> const &Position_, tquaternion<T> const &Rotation_, tmatrix3<T> const &Scale_) : Position(Position_), Rotation(Rotation_), Scale(Scale_) {}

// The identity as a value. STRONG from the inlining budget: in GetMotion 0x2ba00 and Attach 0x15600 a small inline function stands around each transform().
inline transform IdentityTransform() { return transform(); }

template <class T> inline tquaternion<T> Conjugate(tquaternion<T> const &A)                  // 0x2d530
{
	return tquaternion<T>(-A[0], -A[1], -A[2], A[3]);
}

template <class T> inline ttransform<T> Inverse(ttransform<T> const &A)
{
	tquaternion<T> Rotation = Conjugate(A.GetRotation());
	tmatrix3<T> Matrix = ToMatrix(Rotation);
	tmatrix3<T> Scale = Multiply(Multiply(Transpose(Matrix), Inverse(A.GetScale())), Matrix);
	tvector3<T> Position = Multiply(Matrix, Multiply(Scale, -A.GetPosition()));
	return ttransform<T>(Position, Rotation, Scale);
}

// First B, then A.
template <class T> inline ttransform<T> Multiply(ttransform<T> const &A, ttransform<T> const &B) // 0x2ce60
{
	tquaternion<T> Rotation = Multiply(A.GetRotation(), B.GetRotation());
	tmatrix3<T> MatrixA = ToMatrix(A.GetRotation());
	tmatrix3<T> MatrixB = ToMatrix(B.GetRotation());
	tmatrix3<T> Scale = Multiply(Multiply(Multiply(Transpose(MatrixB), A.GetScale()), MatrixB), B.GetScale());
	tvector3<T> Position = A.GetPosition() + Multiply(MatrixA, Multiply(A.GetScale(), B.GetPosition()));
	return ttransform<T>(Position, Rotation, Scale);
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
