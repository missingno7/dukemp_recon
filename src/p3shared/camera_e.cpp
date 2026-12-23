// View point that can be attached to an object.
#define P3_API __declspec(dllexport)
#include "p3/camera_e.h"
#include "heap.h"

camera_e::camera_e()
{
	type |= 0x1000;
	target = NULL;
}

const char *camera_e::get_classname()
{
	return "camera";
}

camera_e::~camera_e()
{
	detach();
}

void camera_e::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	if (owner)
		mass.c_rotation = ((object_e *)owner)->mass.c_rotation;
}

void camera_e::attach(object_e *e)
{
	if (target)
		detach();
	target = e;
	if (target)
		target->refs++;
}

void camera_e::detach()
{
	if (target) {
		target->refs--;
		target = NULL;
	}
}
