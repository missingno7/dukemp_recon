// Bones and skeletons. All names are ours.
#ifndef GRANNY_SKELETON_H
#define GRANNY_SKELETON_H
#include "granny/granny_string.h"
#include "granny/transform.h"

struct bone {                                                    // 0x12c bytes
	transform const &GetRest() const { return Rest; }

	string Name;                                                 // 0x00
	string field_4;                                              // 0x04
	string field_8;                                              // 0x08
	uint32 field_c;                                              // 0x0c
	vector3 field_10;                                            // 0x10
	vector3 field_1c;                                            // 0x1c, the third one is the index of the parent
	transform Rest;                                              // 0x28
	matrix_transform RestMatrix;                                 // 0x68
	bone *Parent;                                                // 0xa8
	transform Current;                                           // 0xac
	matrix_transform CurrentMatrix;                              // 0xec, from the root down
};

class skeleton {                                                 // 0xac bytes
public:
	uint32 GetBoneCount() const;                                 // 0x25b50, the same code as for pose
	bone *GetFirstBone();                                        // 0x15450
	bone *GetEndBone();                                          // 0x15460
	bone *GetBone(uint32 Index);                                 // 0x15500
	bool FindBone(char const *Name, uint32 &Index);              // 0x154a0

	string field_0;                                              // 0x00
	string field_4;                                              // 0x04
	string field_8;                                              // 0x08
	uint32 RootIndex;                                            // 0x0c
	uint32 BoneCount;                                            // 0x10
	uint32 BoneCapacity;                                         // 0x14
	bone *Bones;                                                 // 0x18
	transform Placement;                                         // 0x1c
	uint32 field_5c;                                             // 0x5c
	uint32 field_60[3];                                          // 0x60
	bool field_6c;                                               // 0x6c
};

bone *FindBone(skeleton &Skeleton, string const &Name);          // 0x16480, the end if there is none

#endif
