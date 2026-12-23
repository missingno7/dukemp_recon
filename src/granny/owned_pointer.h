// A pointer that may own its object: bit 0 says "delete it", bit 1 "it came from new[]". Copying hands the ownership over. All names are ours.
#ifndef GRANNY_OWNED_POINTER_H
#define GRANNY_OWNED_POINTER_H
#include "granny/granny_types.h"

template <class T> class owned_pointer {                         // 4 bytes
public:
	owned_pointer();
	owned_pointer(bool Owned, bool Array, T *Pointer);
	owned_pointer(owned_pointer &Other);
	~owned_pointer();                                 // 0x17ea0 for the affector, folded with Free
	void Free();
	owned_pointer &operator=(owned_pointer &Other);               // frees what it owned and takes over
	void Set(bool Owned, bool Array, T *Pointer);                 // 0x16b10, does not free the old pointer
	bool IsOwned() const;
	bool IsArray() const;
	T *GetPointer() const;
	void SetOwned(bool Owned);
	owned_pointer Exchange(T *NewPointer, bool Array);            // returns the old pointer

private:
	enum { OwnedBit = 1, ArrayBit = 2 };

	T *Detach();

	uint32 Bits;                                                 // 0x00
};

template <class T> inline owned_pointer<T>::owned_pointer() : Bits(0) {}

template <class T> inline owned_pointer<T>::owned_pointer(bool Owned, bool Array, T *Pointer) { Set(Owned, Array, Pointer); }

template <class T> inline owned_pointer<T>::owned_pointer(owned_pointer &Other) : Bits(Other.Bits) { Other.SetOwned(false); }

template <class T> inline owned_pointer<T>::~owned_pointer() { Free(); }

template <class T> inline void owned_pointer<T>::Free()
{
	if (IsOwned()) {
		if (IsArray()) {
			T *Old = (T *)(Bits &= ~(OwnedBit | ArrayBit));
			delete[] Old;
		} else {
			T *Old = (T *)(Bits &= ~(OwnedBit | ArrayBit));
			delete Old;
		}
	}
}

template <class T> inline owned_pointer<T> &owned_pointer<T>::operator=(owned_pointer &Other)
{
	if (this != &Other) {
		Free();
		Bits = Other.Bits;
		Other.Bits &= ~OwnedBit;
	}
	return *this;
}

template <class T> inline void owned_pointer<T>::Set(bool Owned, bool Array, T *Pointer)
{
	Bits = (uint32)Pointer;
	if (Owned) {
		Bits |= OwnedBit;
	}
	if (Array) {
		Bits |= ArrayBit;
	}
}

template <class T> inline bool owned_pointer<T>::IsOwned() const { return (Bits & OwnedBit) == OwnedBit; }

template <class T> inline bool owned_pointer<T>::IsArray() const { return (Bits & ArrayBit) == ArrayBit; }

template <class T> inline T *owned_pointer<T>::GetPointer() const { return (T *)(Bits & ~(OwnedBit | ArrayBit)); }

template <class T> inline void owned_pointer<T>::SetOwned(bool Owned)
{
	if (Owned)
		Bits |= OwnedBit;
	else
		Bits &= ~OwnedBit;
}

template <class T> inline owned_pointer<T> owned_pointer<T>::Exchange(T *NewPointer, bool Array)
{
	owned_pointer Old(*this);
	Bits = (uint32)NewPointer | OwnedBit;
	if (Array)
		Bits |= ArrayBit;
	return Old;
}

template <class T> inline T *owned_pointer<T>::Detach()
{
	Bits &= ~(OwnedBit | ArrayBit);
	return (T *)Bits;
}

#endif
