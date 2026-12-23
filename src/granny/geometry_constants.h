// Constants in the 37 files of the library that work with vectors and matrices, behind those of granny_types.h. The names are ours.
// The compiler writes such constants only if an inline function of the unit uses them (test: build/x/t.py), so the header had inline functions like the six below.
// The six numbers stand in .rdata of these files (e.g. 0x5f654-0x5f678). The nine objects have an empty constructor (e.g. 0x1d450-0x1d570).
#ifndef GRANNY_GEOMETRY_CONSTANTS_H
#define GRANNY_GEOMETRY_CONSTANTS_H
#include <float.h>
#include "granny/granny_types.h"

static real32 const Smallest32 = -FLT_MAX;
static real32 const Largest32 = FLT_MAX;
static real32 const Epsilon32 = FLT_EPSILON;
static real64 const Smallest64 = -DBL_MAX;
static real64 const Largest64 = DBL_MAX;
static real64 const Epsilon64 = DBL_EPSILON;

inline real32 Smallest(real32) { return Smallest32; }
inline real32 Largest(real32) { return Largest32; }
inline real32 Epsilon(real32) { return Epsilon32; }
inline real64 Smallest(real64) { return Smallest64; }
inline real64 Largest(real64) { return Largest64; }
inline real64 Epsilon(real64) { return Epsilon64; }

// The constructors 0x13ac0 (vector, all zero) and 0x164e0 (matrix, identity) take a reference to one of these objects and do not use it.
struct zero_tag { zero_tag() {} };
struct identity_tag { identity_tag() {} };
struct empty_constant { empty_constant() {} };
static empty_constant const Constant0;
static empty_constant const Constant1;
static empty_constant const Constant2;
static zero_tag const Zero;
static empty_constant const Constant4;
static empty_constant const Constant5;
static empty_constant const Constant6;
static identity_tag const Identity;
static empty_constant const Constant8;

#endif
