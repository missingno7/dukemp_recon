// granny 0x204b0 (src/granny/section_file.cpp, behind GetEntryCount): 221 of 221 bytes long, 155 differ (instructions agree 0.945), about 25 spellings and a minute of search.py; cause: the original reads the low half of the position first and subtracts it into another register, how the 64 bit position is put together is not known.
#include "granny/section_file.h"

void section_file::Load(uint32 Index)
{
	Loaded = false;
	Tried = false;
	if (Index < GetEntryCount()) {
		file_entry const *Entry = GetEntry(Index);
		file_entry const *Next = GetEntry(Index + 1);
		union {
			struct {
				uint32 Low;
				uint32 High;
			} Part;
			int64 Whole;
		} Position;
		Position.Part.Low = Entry->PositionLow;
		Position.Part.High = Entry->PositionHigh;
		Block.Allocate(Next->PositionLow - Entry->PositionLow);
		if (Stream->Seek(Position.Whole) && Stream->vf_4(Block.GetCount(), Block.Begin())) {
			Loaded = true;
		}
	}
	Tried = true;
}
