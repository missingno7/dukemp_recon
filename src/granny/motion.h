// cas::motion and its two kinds: a table of frames (raw_motion) and three curves (bspline_motion), with the handlers that open them.
// Class names: RTTI. Method and member names are ours.
#ifndef GRANNY_MOTION_H
#define GRANNY_MOTION_H
#include "granny/array.h"
#include "granny/handlers.h"
#include "granny/transform.h"

namespace cas {

class motion {                                                   // vtable 0x5f58c
public:
	virtual real32 GetDuration() = 0;
	virtual bool Sample(real64 Time, bool Loop, transform &Result) = 0;             // no class uses Loop; its name from the one caller
	virtual void ChangeBasis(real32 const *Move, real32 const *Matrix) = 0;
	virtual void Destroy() = 0;
	virtual ~motion() {}
};

struct raw_motion_frame {                                        // 0x44 bytes
	real32 Time;                                                 // 0x00
	real32 Position[3];                                          // 0x04
	real32 Rotation[4];                                          // 0x10
	real32 Scale[9];                                             // 0x20
};

class raw_motion : public motion {                               // 0x0c bytes, vtable 0x5ff7c
public:
	real32 GetDuration();
	bool Sample(real64 Time, bool Loop, transform &Result);
	void ChangeBasis(real32 const *Move, real32 const *Matrix);
	void Destroy() { delete this; }
	raw_motion(uint32 Size, void const *Data);                   // 0x2e470
	~raw_motion();                                               // 0x2e590

private:
	array<raw_motion_frame> Frames;                              // 0x04
};

struct bspline_motion_data {                                     // 0x28 bytes, the knots and the values stand behind it
	uint32 PositionDegree, RotationDegree, ScaleDegree;          // 0x00
	uint32 KnotCount[3];                                         // 0x0c
	uint32 PositionKnots, RotationKnots, ScaleKnots;             // 0x18, which of the three rows of knots
	uint32 field_24;                                             // 0x24
};

class bspline_motion : public motion {                           // 0x4c bytes, vtable 0x5f574
public:
	real32 GetDuration();
	bool Sample(real64 Time, bool Loop, transform &Result);
	void ChangeBasis(real32 const *Move, real32 const *Matrix);
	void Destroy() { delete this; }
	bspline_motion(uint32 Size, void const *Data);               // 0x1c6c0
	~bspline_motion();                                           // 0x1cc00

private:
	array<real32> Knots[3];                                      // 0x04, first and last knot are there three times
	uint32 PositionDegree;                                       // 0x1c, 0 to 3
	uint32 PositionKnots;                                        // 0x20
	array<real32> Positions;                                     // 0x24
	uint32 RotationDegree;                                       // 0x2c
	uint32 RotationKnots;                                        // 0x30
	array<real32> Rotations;                                     // 0x34
	uint32 ScaleDegree;                                          // 0x3c
	uint32 ScaleKnots;                                           // 0x40
	array<real32> Scales;                                        // 0x44
};

class raw_motion_handler : public motion_handler {               // 4 bytes, vtable 0x5ff6c
public:
	motion_handler *Find(uint32 Kind);
	motion *Open(uint32 Kind, uint32 Size, void const *Data);
	raw_motion_handler();                                        // 0x2e1a0
	~raw_motion_handler();                                       // 0x2e1d0
};

class bspline_motion_handler : public motion_handler {           // 4 bytes, vtable 0x5f54c
public:
	motion_handler *Find(uint32 Kind);
	motion *Open(uint32 Kind, uint32 Size, void const *Data);
	bspline_motion_handler();                                    // 0x1b790
	~bspline_motion_handler();                                   // 0x2e1d0
};

}
#endif
