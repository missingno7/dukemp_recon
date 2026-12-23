// Which bone of an object each transform of a pose belongs to. All names are ours.
#ifndef GRANNY_BONE_BINDING_H
#define GRANNY_BONE_BINDING_H
#include "granny/array.h"
#include "granny/skeleton.h"

class bone_binding {                                             // 0x10 bytes
public:
	transform const &GetOffset(uint32 Index) const;              // 0x1df20
	bone *GetBone(uint32 Index) const;                           // 0x1df30
	int Build(skeleton &From, skeleton &To, skeleton &Object, uint32 Count, string const *Names); // 0x1df40, always 0
	bone_binding();                                              // 0x1e390
	~bone_binding();                                             // 0x1e410

private:
	array<transform> Offsets;                                    // 0x00
	array<bone *> Bones;                                         // 0x08
};

#endif
