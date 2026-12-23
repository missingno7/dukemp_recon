// granny.dll 0x1db70-0x1dd10: cas::null_affector, an affector that does nothing. The file name is inferred from the class (RTTI).
#include "granny/animation_affector.h"

namespace cas {

null_affector::null_affector() : Duration(0.0)
{
	SetUncontrolled(false);
}

null_affector::~null_affector() {}

real64 null_affector::GetDuration() { return Duration; }

void null_affector::Affect(real64 From, real64 To, real64 LocalTime, real32 Weight) {}

void null_affector::Notify(void *Object, int Kind) {}

}
