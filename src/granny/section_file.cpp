// granny.dll 0x20390-0x20930. The file name is ours.
#include "granny/section_file.h"

// Every Granny file starts with these 64 bytes; the reader looks for them at every multiple of 512 (0x5f8bc).
static uint8 const FileMark[64] = {
	0x2A, 0x30, 0x39, 0x04, 0x18, 0x46, 0x6C, 0x66, 0x8D, 0x6D, 0x26, 0x23, 0x9A, 0x52, 0xC1, 0x7A,
	0x70, 0x10, 0xE0, 0x44, 0x84, 0x23, 0x26, 0x32, 0x25, 0x3C, 0x0A, 0x64, 0xF7, 0x26, 0x61, 0x1F,
	0x25, 0x3C, 0x0A, 0x64, 0xF7, 0x26, 0x61, 0x1F, 0x44, 0x68, 0x2A, 0x3B, 0xA8, 0x78, 0xE4, 0x61,
	0x58, 0x58, 0x71, 0x5F, 0x08, 0x39, 0xAC, 0x1D, 0x7A, 0x3D, 0x21, 0x7F, 0x60, 0x4A, 0xF6, 0x37
};

bool section_file::IsGood() const { return Good; }

bool section_file::IsLoaded() const { return Loaded; }

uint32 section_file::GetEntryCount() const { return Head.EntryCount ? Head.EntryCount - 1 : 0; }

// The two halves are stored high part first.
inline int64 GetPosition(file_entry const *Entry)
{
	union {
		struct {
			uint32 Low;
			uint32 High;
		} Part;
		int64 Whole;
	} Result;
	Result.Part.Low = Entry->PositionLow;
	Result.Part.High = Entry->PositionHigh;
	return Result.Whole;
}

void section_file::Load(uint32 Index)
{
	Loaded = false;
	Tried = false;
	if (Index < GetEntryCount()) {
		file_entry const *Entry = GetEntry(Index);
		file_entry const *Next = GetEntry(Index + 1);
		int64 Position = GetPosition(Entry);
		int64 End = GetPosition(Next);
		Block.Allocate((uint32)(End - Position));
		if (Stream->Seek(Position) && Stream->vf_4(Block.GetCount(), Block.Begin())) {
			Loaded = true;
		}
	}
	Tried = true;
}

file_entry const *section_file::GetEntry(uint32 Index) const { return &Entries[Index]; }

section_tree const *section_file::GetTree() const { return (section_tree const *)&Block[0]; }

section_node const *section_file::GetNode(uint32 Index) const { return &((section_tree const *)&Block[0])->Nodes[Index]; }

uint32 section_file::GetNodeCount() const { return GetTree()->NodeCount; }

uint8 *section_file::GetData(uint32 Index) const
{
	section_node const *Node = GetNode(Index);
	return (uint8 *)&Block[Node->Offset];
}

uint32 section_file::GetSize(uint32 Index) const
{
	uint32 Result = 0;
	uint32 Next = Index + 1;
	if (Next < GetNodeCount()) {
		section_node const *Node = GetNode(Index);
		Result = GetNode(Next)->Offset - Node->Offset;
	}
	return Result;
}

uint32 section_file::GetSize(uint32 Index, uint32 Offset) const { return GetSize(Index) - Offset; }

section_file::section_file(cas::read_stream *NewStream) : Stream(NewStream)
{
	uint8 const *At = FileMark;
	uint8 Byte;
	while (NewStream->Read(1, &Byte)) {
		if (Byte == *At) {
			++At;
			if (At == FileMark + sizeof(FileMark)) {
				NewStream->SetOrigin(NewStream->GetPosition() - sizeof(FileMark));
				NewStream->Seek(sizeof(FileMark));
				if (NewStream->vf_4(sizeof(Head), &Head) && Head.Type == 0xCA5E0000) {
					Entries.Allocate(Head.EntryCount);
					if (NewStream->vf_4(Entries.GetCount() * sizeof(file_entry), Entries.Begin())) {
						Good = true;
					}
				}
				break;
			}
		} else {
			if (Byte) {
				int64 const Next = (NewStream->GetPosition() / 512 + 1) * 512;
				NewStream->Seek(Next);
			}
			At = FileMark;
		}
	}
}

section_file::~section_file() {}
