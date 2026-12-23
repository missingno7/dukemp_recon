// cas::rst_controller, an animation that was read from a file. Class name: RTTI. Member and method names are ours.
#ifndef GRANNY_RST_CONTROLLER_H
#define GRANNY_RST_CONTROLLER_H
#include "granny/granny_types.h"
class bone_binding;
class string;
struct transform;

namespace cas {

class rst_controller {                                           // 0x60 bytes, vtable 0x5fe84
public:
	rst_controller();                                            // 0x2c2e0
	virtual ~rst_controller();
	real64 GetDuration() const { return Duration; }
	uint32 GetBoneCount() const { return BoneCount; }
	string const *GetBoneNames() const { return BoneNames; }
	void ApplyBones(bone_binding &Binding, real64 Time, real32 Weight);              // 0x2b8e0
	bool GetMotion(real64 From, real64 To, transform &Motion, bool Loop);            // 0x2ba00, of the root between two times
	bool GetPlacement(real64 Time, transform &Placement, bool Loop);                 // 0x2c080, of the root at a time
	void Unload();                                               // empty

private:
	real64 Duration;                                             // 0x08
	char field_10[0xc];                                          // 0x10
	uint32 BoneCount;                                            // 0x1c
	uint32 field_20;                                             // 0x20
	string *BoneNames;                                           // 0x24
	char field_28[0x38];                                         // 0x28
};

}

#endif
