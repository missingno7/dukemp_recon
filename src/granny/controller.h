// What drives the skeletons and their affectors (0x16de0-0x17f60). All names are ours.
#ifndef GRANNY_CONTROLLER_H
#define GRANNY_CONTROLLER_H
#include "granny/owner_list.h"
#include "granny/animation_affector.h"
#include "granny/owned_pointer.h"

class skeleton;

extern uint32 FrameNumber;                                       // 0x75ee4, skeletons update once for each number
extern bool field_75ee8;                                         // 0x75ee8, set while the skeletons update


struct frame_scope {                                             // lives while the skeletons update
	frame_scope() { field_75ee8 = true; }
	~frame_scope()                                               // 0x17a50
	{
		uint32 Next = FrameNumber + 1;
		field_75ee8 = false;
		FrameNumber = Next;
	}
};

class controller {                                               // 0x38 bytes
public:
	controller(void *New0, void *New4);                          // 0x174b0
	~controller();                                               // 0x177b0
	bool Add(owned_pointer<skeleton> &Skeleton);                 // 0x16ff0
	owned_pointer<skeleton> RemoveSkeleton(skeleton *Skeleton);  // 0x17020
	bool AddAffector(owned_pointer<cas::animation_affector> &Affector);          // 0x17180
	owned_pointer<cas::animation_affector> RemoveAffector(cas::animation_affector *Affector); // 0x171a0
	void NotifyRemoved(void *Object, bool UncontrolledOnly);     // 0x172d0
	void SetPriority(cas::animation_affector *Affector, real32 Priority);        // 0x172f0
	bool SetTime(real64 NewTime);                                // 0x17440
	bool AddTime(real64 Delta);                                  // 0x17480
	void Refresh();                                              // 0x174a0
	real64 GetTime() const;                                      // folded onto 0x2f3b0
	void AdvanceAffectors(real64 From);                          // 0x17910
	void UpdateSkeletons();                                      // 0x179e0
	void Notify(void *Object, int Kind, bool UncontrolledOnly);  // 0x17a70

private:
	void *field_0;                                               // 0x00
	void *field_4;                                               // 0x04
	real64 Time;                                                 // 0x08
	owner_list<owned_pointer<skeleton> > Skeletons;              // 0x10
	owner_list<owned_pointer<cas::animation_affector> > Affectors;    // 0x20
	owner_list<owned_pointer<cas::animation_affector> >::iterator Last; // 0x30, the affector that stays at the end
};

#endif
