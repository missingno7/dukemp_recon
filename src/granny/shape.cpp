// granny.dll 0x25a10-0x264d0. The file name is ours.
#include "granny/shape.h"

uint32 point_lists::GetPointCount() const { return PointCount; }

uint32 point_lists::GetSetCount() const { return Sets.GetCount(); }

uint32 shape::GetWeightedCount() const { return Offsets.GetCount(); }

uint32 shape::GetTriangleCount() const { return TriangleCount; }

uint32 shape::GetPointListCount() const { return Points.GetCount(); }

real32 const *point_lists::GetPoint(uint32 Index) const
{
	if (Index < PointCount) {
		return Points + Index * 3;
	}
	return 0;
}

real32 const *point_lists::GetNormal(uint32 Index) const
{
	if (Index < NormalCount) {
		return Normals + Index * 3;
	}
	return 0;
}

uint32 point_lists::GetExtraCount(uint32 Set) const
{
	uint32 Result = 0;
	if (Set < GetSetCount()) {
		Result = Sets[Set].Count;
	}
	return Result;
}

real32 const *point_lists::GetExtra(uint32 Set, uint32 Index) const
{
	real32 const *Result = 0;
	if (Index < GetExtraCount(Set)) {
		Result = Sets[Set].Values + Sets[Set].Width * Index;
	}
	return Result;
}

void point_lists::Read(section const &Section)
{
	Clear();
	if (Section.GetType() == 0xCA5E0603) {
		for (section Child = Section.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0804: {
					Sets.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Set = Child.GetChildren(); Set.IsValid(); ++Set) {
						point_set &Entry = Sets[Index++];
						uint32 const *Width = (uint32 const *)Set.GetData();
						Entry.Width = *Width;
						Entry.Count = Set.GetSize(4) / (*Width * 4);
						Entry.Values = (real32 const *)Set.GetData(4);
					}
					break;
				}
				case 0xCA5E0802: {
					NormalCount = Child.GetSize(0) / 12;
					Normals = (real32 const *)Child.GetData(0);
					break;
				}
				case 0xCA5E0801: {
					PointCount = Child.GetSize(0) / 12;
					Points = (real32 const *)Child.GetData(0);
					break;
				}
			}
		}
	}
}

point_lists::point_lists() { Clear(); }

point_lists::~point_lists() {}

void point_lists::Clear()
{
	PointCount = 0;
	Points = 0;
	NormalCount = 0;
	Normals = 0;
	Sets.Allocate(0);
}

uint32 shape::GetWeightOffset(uint32 Point) const
{
	uint32 Result = 0;
	if (Point < GetWeightedCount()) {
		Result = Offsets[Point];
	}
	return Result;
}

void shape::CopyWeights(array<weight_word> &Weights) const
{
	if (WeightData) {
		Weights.Allocate(WeightSize);
		MemoryCopy(Weights.Begin(), WeightData, WeightSize * sizeof(uint32));
	}
}

uint32 shape::GetPointNumber(uint32 Triangle, uint32 Corner) const
{
	uint32 Result = 0;
	if (Triangle < GetTriangleCount() && Corner < 3) {
		Result = Indices[Triangle * 6 + Corner];
	}
	return Result;
}

uint32 shape::GetNormalNumber(uint32 Triangle, uint32 Corner) const
{
	uint32 Result = 0;
	if (Triangle < GetTriangleCount() && Corner < 3) {
		Result = Indices[Triangle * 6 + Corner + 3];
	}
	return Result;
}

point_lists *shape::GetPoints(uint32 Index)
{
	point_lists *Result = 0;
	if (Index < GetPointListCount()) {
		Result = &Points[Index];
	}
	return Result;
}

// The same text as the list reader of granny_file (ReadList), expanded here.
template <class T> inline void ReadParts(section const &Source, array<T> &List, uint32 First, bool Wanted)
{
	if (Wanted) {
		List.Resize(Source.GetChildCount() + First, true);
		for (section Part = Source.GetChildren(); Part.IsValid(); ++Part) {
			List[First++].Read(Part);
		}
	}
}

void shape::Read(section const &Section)
{
	Clear();
	if (Section.GetType() == 0xCA5E0601) {
		for (section Child = Section.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0604:
					ReadParts(Child, Points, 0, true);
					break;
				case 0xCA5E0702: {
					shape_weights_data const *Head = (shape_weights_data const *)Child.GetData();
					WeightSize = Child.GetSize(12) >> 2;
					WeightData = (uint32 const *)Child.GetData(12);
					Offsets.Allocate(Head->PointCount);
					Number = Head->Number;
					uint32 const *Entry = WeightData;
					uint32 const *End = WeightData + WeightSize;
					for (uint32 Point = 0; Point < Offsets.GetCount() && Entry < End; ++Point) {
						Offsets[Point] = Entry - WeightData;
						Entry += *Entry * 2 + 1;
					}
					break;
				}
				case 0xCA5E0901: {
					TriangleCount = Child.GetSize(0) / 24;
					Indices = (uint32 const *)Child.GetData(0);
					break;
				}
			}
		}
	}
}

shape::shape() { Clear(); }

shape::~shape() {}

void shape::Clear()
{
	Number = 0;
	Offsets.Allocate(0);
	WeightSize = 0;
	WeightData = 0;
	TriangleCount = 0;
	Indices = 0;
	Points.Allocate(0);
}
