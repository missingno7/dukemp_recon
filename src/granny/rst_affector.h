// cas::rst_affector plays a rst_controller on a skeleton. Class name: RTTI. Member and method names are ours.
#ifndef GRANNY_RST_AFFECTOR_H
#define GRANNY_RST_AFFECTOR_H
#include "granny/animation_affector.h"
#include "granny/bone_binding.h"
#include "granny/counted.h"
#include "granny/rst_controller.h"

namespace cas {

class rst_affector : public animation_affector {                 // 0x88 bytes, vtable 0x5fed4
public:
	rst_affector(reference<rst_controller> const &Controller, uint32 Field64, skeleton &From, skeleton &To, skeleton *Object); // 0x2dbb0
	~rst_affector();                                             // 0x2dca0
	real64 GetDuration();                                        // 0x2da30
	void Affect(real64 From, real64 To, real64 LocalTime, real32 Weight); // 0x2da40
	void Notify(void *Object, int Kind);                         // 0x2db90

private:
	reference<rst_controller> Controller;                        // 0x60
	uint32 field_64;                                             // 0x64
	skeleton *Object;                                            // 0x68
	bone_binding Binding;                                        // 0x6c
	real64 Duration;                                             // 0x80
};

}

#endif
