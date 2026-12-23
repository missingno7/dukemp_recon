// Objects shared by reference: a collection owns them, a reference keeps one alive, a lock also keeps its data loaded. All names are ours.
#ifndef GRANNY_COUNTED_H
#define GRANNY_COUNTED_H
#include "granny/owned_pointer.h"

template <class T> class collection;
template <class T> class reference;

template <class T> struct counted {                              // 12 bytes
	collection<T> *Owner;                                        // 0x00
	owned_pointer<T> Object;                                     // 0x04
	uint16 ReferenceCount;                                       // 0x08
	uint16 LockCount;                                            // 0x0a
};

template <class T> class collection {
public:
	reference<T> Add(owned_pointer<T> &Object);                  // 0x188b0 for mesh
};

template <class T> class reference {                             // 4 bytes
public:
	reference(reference const &Other);                           // 0x19020
	~reference();                                                // 0x19040 for mesh, 0x19b30 for texture

private:
	counted<T> *Counted;                                         // 0x00
};

template <class T> class lock {                                  // 16 bytes
public:
	lock(reference<T> const &Reference);                         // 0x191f0
	~lock();                                                     // 0x19220
	T *GetObject() const { return Object; }

private:
	counted<T> *Counted;                                         // 0x00
	collection<T> *Owner;                                        // 0x04
	counted<T> *SameCounted;                                     // 0x08
	T *Object;                                                   // 0x0c
};

#endif
