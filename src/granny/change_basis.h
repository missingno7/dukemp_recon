// Functions of the unit 0x1e770 that move a position, a rotation and a scale into another system of coordinates. All names are ours.
#ifndef GRANNY_CHANGE_BASIS_H
#define GRANNY_CHANGE_BASIS_H
#include "granny/granny_types.h"

void ChangePositionBasis(real32 const *Move, real32 const *Matrix, real32 *Position);                // 0x1e980
void ChangeRotationBasis(real32 const *Matrix, real32 const *InverseMatrix, real32 *Rotation);       // 0x1ea80
void ChangeScaleBasis(real32 const *Matrix, real32 const *InverseMatrix, real32 *Scale);             // 0x1ecd0
void ChangeBasis(real32 const *Move, real32 const *Matrix, real32 const *InverseMatrix, real32 *Position, real32 *Rotation, real32 *Scale);  // 0x1ee30
real32 Dot4(real32 const *A, real32 const *B);                   // 0x1efe0

#endif
