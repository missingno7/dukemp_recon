// Objects shared by reference: a collection owns them, a reference keeps one alive, a lock also keeps its data loaded. All names are ours.
#ifndef GRANNY_COUNTED_H
#define GRANNY_COUNTED_H
#include "granny/owned_pointer.h"
#include "granny/owner_list.h"

template <class T> class collection;
template <class T> class reference;

template <class T> struct counted {                              // 12 bytes
	counted(collection<T> *NewOwner, owned_pointer<T> &NewObject) : Owner(NewOwner), Object(NewObject), ReferenceCount(0), LockCount(0) {}

	~counted();                                                  // 0x18850 for mesh
	void Unload()
	{
		if (Object.GetPointer()) {
			Object.GetPointer()->Unload();
		}
	}

	collection<T> *Owner;                                        // 0x00
	owned_pointer<T> Object;                                     // 0x04
	uint16 ReferenceCount;                                       // 0x08
	uint16 LockCount;                                            // 0x0a
};

// Owns the objects of one class. An object is in one of three lists: the first, the second (put aside by Hold) or the third (nobody refers to it any more).
template <class T> class collection {                            // 0x30 bytes
public:
	typedef owned_pointer<counted<T> > element;

	reference<T> Add(owned_pointer<T> &Object);                  // 0x188b0 for mesh
	int GetCount() const;                                        // 0x19540
	reference<T> GetFirst() const;                               // 0x189e0
	void Hold(reference<T> const &Reference);                    // 0x18a00 for mesh, 0x19550 for texture
	void Hold(counted<T> *Counted);                              // 0x18a30
	void Release(counted<T> *Counted);                           // 0x18a60 for mesh, the last reference has gone
	int GetUnusedCount() const;                                  // 0x19730
	counted<T> *GetUnused();                                     // 0x18c10 for mesh
	void Delete(counted<T> *Counted);                            // 0x18c30 for mesh, 0x19740 for texture, only for objects nobody refers to
	void Restore();                                              // 0x18d50
	collection();                                                // 0x18d80
	~collection();                                               // 0x18db0 for mesh

private:
	void Move(owner_list<element> &To, owner_list<element> &From, typename owner_list<element>::iterator Position);

	owner_list<element> First;                                   // 0x00
	owner_list<element> Second;                                  // 0x10
	owner_list<element> Third;                                   // 0x20
};

template <class T> class reference {                             // 4 bytes
public:
	reference(counted<T> *NewCounted) : Counted(NewCounted) { ++Counted->ReferenceCount; }
	reference(reference const &Other);                           // 0x19020
	reference &operator=(reference const &Other);                // 0x19b00 for texture
	~reference();                                                // 0x19040 for mesh, 0x19b30 for texture

	counted<T> *Counted;                                         // 0x00
};

// A second lock class with the same layout: its constructor is folded with that of lock, its destructor (0x19060) is another function.
template <class T> class read_lock {                             // 16 bytes
public:
	read_lock(reference<T> const &NewReference);                 // 0x191f0
	~read_lock();                                                // 0x19060
	T *GetObject() const { return Object; }

private:
	reference<T> Reference;                                      // 0x00
	collection<T> *Owner;                                        // 0x04
	counted<T> *SameCounted;                                     // 0x08
	T *Object;                                                   // 0x0c
};

template <class T> class lock {                                  // 16 bytes
public:
	lock(reference<T> const &NewReference);                      // 0x191f0
	~lock();                                                     // 0x19220
	T *GetObject() const { return Object; }

private:
	reference<T> Reference;                                      // 0x00
	collection<T> *Owner;                                        // 0x04
	counted<T> *SameCounted;                                     // 0x08
	T *Object;                                                   // 0x0c
};

#endif
