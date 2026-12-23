// cas::pose_affector holds the bones of an object in one pose. Class name: RTTI. Member and method names are ours.
#ifndef GRANNY_POSE_AFFECTOR_H
#define GRANNY_POSE_AFFECTOR_H
#include "granny/animation_affector.h"
#include "granny/bone_binding.h"
#include "granny/pose.h"

namespace cas {

class pose_affector : public animation_affector {                // 0x88 bytes, vtable 0x5ffdc
public:
	pose_affector(pose *Pose, real64 Duration, skeleton &From, skeleton &To, skeleton *Object); // 0x2e990
	~pose_affector();                                            // 0x2ea50
	real64 GetDuration();                                        // 0x2e870
	void Affect(real64 From, real64 To, real64 LocalTime, real32 Weight); // 0x2e880
	void Notify(void *Object, int Kind);                         // 0x2e970

private:
	pose *Pose;                                                  // 0x60
	real64 Duration;                                             // 0x68
	skeleton *Object;                                            // 0x70
	bone_binding Binding;                                        // 0x74
};

}
#endif
