// granny.dll 0x24ff0-0x25a10. The file name is ours.
#include "granny/shape.h"

void triangle_set::Read(section const &Source)
{
	switch (Source.GetType()) {
		case 0xCA5E0E05: {
			Size = Source.GetSize(0) >> 2;
			Constant = (real32 const *)Source.GetData(0);
			break;
		}
		case 0xCA5E0E04: {
			this->Source = *(uint32 const *)Source.GetData();
			break;
		}
	}
}

triangle_set::triangle_set() { Clear(); }

void triangle_set::Clear()
{
	Size = 0;
	Constant = 0;
	Source = 0;
	Column = 0;
}

triangle_set::~triangle_set() {}

uint32 triangle_group::GetPart() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->Part;
	}
	return Result;
}

uint32 triangle_group::GetMaterial() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->Material;
	}
	return Result;
}

uint32 triangle_groups::GetNumber() const
{
	uint32 Result = 0;
	if (Data) {
		Result = Data->Number;
	}
	return Result;
}

uint32 triangle_group::GetCount() const { return Count; }

uint32 triangle_group::GetColumnCount() const { return ColumnCount; }

uint32 triangle_group::GetSetCount() const { return Sets.GetCount(); }

uint32 triangle_groups::GetCount() const { return Groups.GetCount(); }

real32 const *triangle_group::GetConstant(uint32 Set) const
{
	real32 const *Result = 0;
	if (Set < GetSetCount()) {
		Result = Sets[Set].Constant;
	}
	return Result;
}

uint32 triangle_group::GetSource(uint32 Set) const
{
	uint32 Result = 0;
	if (Set < GetSetCount()) {
		Result = Sets[Set].Source;
	}
	return Result;
}

uint32 triangle_group::GetTriangle(uint32 Index) const
{
	uint32 Result = 0;
	if (Index < GetCount()) {
		Result = *GetRecord(Index);
	}
	return Result;
}

uint32 triangle_group::GetCorner(uint32 Index, uint32 Corner, uint32 Set) const
{
	uint32 Result = 0;
	if (Index < GetCount() && Corner < 3 && Set < GetSetCount()) {
		if (!Sets[Set].Constant) {
			Result = GetRecord(Index)[GetColumnCount() * Corner + Sets[Set].Column + 1];
		}
	}
	return Result;
}

void triangle_group::Read(section const &Section)
{
	Clear();
	if (Section.GetType() == 0xCA5E0E02) {
		Data = (triangle_group_data const *)Section.GetData();
		for (section Child = Section.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0E06: {
					Count = *(uint32 const *)Child.GetData();
					Records = (uint32 const *)Child.GetData(4);
					break;
				}
				case 0xCA5E0E03: {
					Sets.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Set = Child.GetChildren(); Set.IsValid(); ++Set) {
						Sets[Index].Read(Set);
						if (!Sets[Index].Size) {
							Sets[Index].Column = ColumnCount++;
						}
						++Index;
					}
					break;
				}
			}
		}
	}
}

triangle_group::triangle_group() { Clear(); }

triangle_group::~triangle_group() {}

void triangle_group::Clear()
{
	Data = 0;
	ColumnCount = 0;
	Sets.Allocate(0);
	Count = 0;
	Records = 0;
}

uint32 const *triangle_group::GetRecord(uint32 Index) const { return Records + (GetColumnCount() * 3 + 1) * Index; }

triangle_group *triangle_groups::GetGroup(uint32 Index)
{
	triangle_group *Result = 0;
	if (Index < GetCount()) {
		Result = &Groups[Index];
	}
	return Result;
}

void triangle_groups::Read(section const &Section)
{
	Clear();
	if (Section.GetType() == 0xCA5E0E00) {
		Data = (triangle_groups_data const *)Section.GetData();
		for (section Child = Section.GetChildren(); Child.IsValid(); ++Child) {
			switch (Child.GetType()) {
				case 0xCA5E0E07: {
					Groups.Allocate(Child.GetChildCount());
					uint32 Index = 0;
					for (section Group = Child.GetChildren(); Group.IsValid(); ++Group) {
						Groups[Index++].Read(Group);
					}
					break;
				}
			}
		}
	}
}

triangle_groups::triangle_groups() { Clear(); }

triangle_groups::~triangle_groups() {}

void triangle_groups::Clear()
{
	Data = 0;
	Groups.Allocate(0);
}
