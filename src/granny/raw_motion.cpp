// granny.dll 0x2dee0-0x2e660, classes cas::raw_motion_handler and cas::raw_motion. The file name is inferred from the classes (RTTI).
#include "granny/motion.h"
#include "granny/change_basis.h"
#include "granny/vector_types.h"

namespace cas {

motion_handler *raw_motion_handler::Find(uint32 Kind) { return Kind == 0 ? this : 0; }

motion *raw_motion_handler::Open(uint32 Kind, uint32 Size, void const *Data)
{
	motion *Result = 0;
	if (Find(Kind)) {
		Result = new raw_motion(Size, Data);
	}
	return Result;
}

raw_motion_handler::raw_motion_handler() {}

raw_motion_handler::~raw_motion_handler() {}

real32 raw_motion::GetDuration()
{
	real32 Result = 0.0f;
	if (Frames.GetCount() > 0) {
		Result = Frames[Frames.GetCount() - 1].Time;
	}
	return Result;
}

bool raw_motion::Sample(real64 Time, bool Loop, transform &Result)
{
	bool Found = false;
	if (Frames.GetCount()) {
		uint32 Index = 0;
		while (Index < Frames.GetCount() && Frames[Index].Time < Time) {
			++Index;
		}
		if (Index == Frames.GetCount()) {
			--Index;
		}
		raw_motion_frame const &Frame = Frames[Index];
		Result.Position = vector3(Frame.Position);
		Result.Rotation = quaternion(Frame.Rotation);
		Result.Scale = matrix3(Frame.Scale);
		Found = true;
	}
	return Found;
}

void raw_motion::ChangeBasis(real32 const *Move, real32 const *Matrix)
{
	matrix3 InverseMatrix;
	InverseMatrix = Inverse(matrix3(Matrix));
	for (uint32 Index = 0; Index < Frames.GetCount(); ++Index) {
		raw_motion_frame *Frame = Frames.Begin() + Index;
		::ChangeBasis(Move, Matrix, InverseMatrix[0], Frame->Position, Frame->Rotation, Frame->Scale);
	}
}

raw_motion::raw_motion(uint32 Size, void const *Data)
{
	uint32 Count = Size / sizeof(raw_motion_frame);
	Frames.Allocate(Count);
	MemoryCopy(&Frames[0], Data, Frames.GetCount() * sizeof(raw_motion_frame));
}

raw_motion::~raw_motion() {}

}
