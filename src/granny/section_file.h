// A Granny file: a head, a table of entries, and one loaded entry with its tree of numbered nodes. All names are ours.
#ifndef GRANNY_SECTION_FILE_H
#define GRANNY_SECTION_FILE_H
#include "granny/array.h"
#include "granny/streams.h"

struct file_head {                                               // 0x20 bytes
	uint32 Type;                                                 // 0x00, 0xca5e0000
	uint32 EntryCount;                                           // 0x04, one more than there are entries
	uint32 field_8[6];
};

struct file_entry {                                              // 0x14 bytes
	uint32 Type;
	uint32 PositionHigh;                                         // 0x04
	uint32 PositionLow;                                          // 0x08
	uint32 field_c[2];
};

struct section_node {                                            // 0x0c bytes
	uint32 Type;                                                 // 0x00
	uint32 Offset;                                               // 0x04, of its data from the start of the entry
	uint32 DescendantCount;                                      // 0x08, they stand behind the node
};

struct section_tree {                                            // the start of a loaded entry
	uint32 NodeCount;
	uint32 field_4[3];
	section_node Nodes[1];                                       // 0x10
};

class section_file {                                             // 0x38 bytes
public:
	bool IsGood() const;                                         // 0x20480
	bool IsLoaded() const;                                       // 0x20490
	uint32 GetEntryCount() const;                                // 0x204a0
	void Load(uint32 Index);                                     // 0x204b0
	file_entry const *GetEntry(uint32 Index) const;              // 0x20590
	section_tree const *GetTree() const;                         // 0x205a0
	section_node const *GetNode(uint32 Index) const;             // 0x205b0
	uint32 GetNodeCount() const;                                 // 0x205d0
	uint8 *GetData(uint32 Index) const;                          // 0x205e0
	uint32 GetSize(uint32 Index) const;                          // 0x20600
	uint32 GetSize(uint32 Index, uint32 Offset) const;           // 0x20650
	section_file(cas::read_stream *NewStream);                   // 0x20670
	~section_file();                                             // 0x20860

private:
	bool Good;                                                   // 0x00
	bool Tried;                                                  // 0x01
	bool Loaded;                                                 // 0x02
	cas::read_stream *Stream;                                    // 0x04
	file_head Head;                                              // 0x08
	array<file_entry> Entries;                                   // 0x28
	array<uint8> Block;                                          // 0x30
};

#endif
