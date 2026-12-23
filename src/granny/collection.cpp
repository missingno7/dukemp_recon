// granny.dll 0x18640-0x1b2f0: the collections that own meshes, textures and controllers, and what keeps one object of them alive or loaded.
// File, class and member names are ours, but the class names mesh (ours) and cas::rst_controller (RTTI).
// Not equal yet: Release and the destructors of lock and read_lock. Length, calls and stack are those of the original, only the registers of `this` and of the
// second list are exchanged. 12,000 spellings, dead code and other texts of owned_pointer::Free do not change that.
#include "granny/geometry_constants.h"
#include "granny/counted.h"
#include "granny/mesh.h"
#include "granny/rst_controller.h"
#include "granny/texture_store.h"

void mesh::Unload() {}

void cas::rst_controller::Unload() {}

template <class T> counted<T>::~counted() {}

template <class T> collection<T>::collection() {}

template <class T> collection<T>::~collection() {}

template <class T> reference<T> collection<T>::Add(owned_pointer<T> &Object)
{
	element Element(true, false, new counted<T>(this, Object));
	First.Add(Element);
	return Element.GetPointer();
}

template <class T> int collection<T>::GetCount() const { return First.GetCount(); }

template <class T> int collection<T>::GetUnusedCount() const { return Third.GetCount(); }

template <class T> reference<T> collection<T>::GetFirst() const { return (*First.Begin()).GetPointer(); }

template <class T> void collection<T>::Move(owner_list<element> &To, owner_list<element> &From, typename owner_list<element>::iterator Position)
{
	element Element(From.Remove(Position));
	To.Add(Element);
}

template <class T> void collection<T>::Hold(reference<T> const &Reference) { Move(Second, First, First.Find(Reference.Counted)); }

template <class T> void collection<T>::Hold(counted<T> *Counted) { Move(Second, First, First.Find(Counted)); }

template <class T> void collection<T>::Restore()
{
	while (Second.GetCount()) {
		Move(First, Second, Second.Begin());
	}
}

template <class T> counted<T> *collection<T>::GetUnused()
{
	counted<T> *Result = 0;
	if (Third.GetCount() > 0) {
		Result = (*Third.Begin()).GetPointer();
	}
	return Result;
}

template <class T> void collection<T>::Delete(counted<T> *Counted) { Third.Remove(Third.Search(Counted)); }

template <class T> reference<T>::reference(reference const &Other)
{
	++Other.Counted->ReferenceCount;
	Counted = Other.Counted;
}

template <class T> reference<T>::~reference()
{
	if (--Counted->ReferenceCount == 0) {
		Counted->Owner->Release(Counted);
	}
}

template <class T> reference<T> &reference<T>::operator=(reference const &Other)
{
	if (this != &Other) {
		if (--Counted->ReferenceCount == 0) {
			Counted->Owner->Release(Counted);
		}
		Counted = Other.Counted;
		++Counted->ReferenceCount;
	}
	return *this;
}

template <class T> lock<T>::lock(reference<T> const &NewReference) : Reference(NewReference)
{
	counted<T> *Counted = Reference.Counted;
	++Counted->LockCount;
	Owner = Counted->Owner;
	SameCounted = Counted;
	Object = Counted->Object.GetPointer();
}

template <class T> lock<T>::~lock()
{
	--Reference.Counted->LockCount;
}

template <class T> read_lock<T>::read_lock(reference<T> const &NewReference) : Reference(NewReference)
{
	counted<T> *Counted = Reference.Counted;
	++Counted->LockCount;
	Owner = Counted->Owner;
	SameCounted = Counted;
	Object = Counted->Object.GetPointer();
}

template <class T> read_lock<T>::~read_lock()
{
	--Reference.Counted->LockCount;
}

template <class T> void collection<T>::Release(counted<T> *Counted)
{
	Counted->Unload();
	typename owner_list<element>::iterator Position = First.Search(Counted);
	if (Position == First.End()) {
		Move(Third, Second, Second.Find(Counted));
	} else {
		First.Remove(First.Find(Counted));
	}
}

template struct counted<mesh>;
template class collection<mesh>;
template class reference<mesh>;
template class read_lock<mesh>;
template class lock<mesh>;
template struct counted<texture>;
template class collection<texture>;
template class reference<texture>;
template class read_lock<texture>;
template class lock<texture>;
template struct counted<cas::rst_controller>;
template class collection<cas::rst_controller>;
template class reference<cas::rst_controller>;
template class read_lock<cas::rst_controller>;
template class lock<cas::rst_controller>;
