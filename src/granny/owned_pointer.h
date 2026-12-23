// A pointer that may own its object: bit 0 says "delete it", bit 1 "it came from new[]". Copying hands the ownership over. All names are ours.
#ifndef GRANNY_OWNED_POINTER_H
#define GRANNY_OWNED_POINTER_H
#include "granny/granny_types.h"

template <class T> class owned_pointer {                         // 4 bytes
public:
	owned_pointer() : Bits(0) {}
	owned_pointer(bool Owned, bool Array, T *Pointer) { Set(Owned, Array, Pointer); }
	owned_pointer(owned_pointer &Other) : Bits(Other.Bits) { Other.SetOwned(false); }
	~owned_pointer() { Free(); }                                 // 0x17ea0 for the affector, folded with Free
	void Free()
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
	owned_pointer &operator=(owned_pointer &Other)               // frees what it owned and takes over
	{
		if (this != &Other) {
			Free();
			Bits = Other.Bits;
			Other.Bits &= ~OwnedBit;
		}
		return *this;
	}
	void Set(bool Owned, bool Array, T *Pointer)                 // 0x16b10, does not free the old pointer
	{
		Bits = (uint32)Pointer;
		if (Owned) {
			Bits |= OwnedBit;
		}
		if (Array) {
			Bits |= ArrayBit;
		}
	}
	bool IsOwned() const { return (Bits & OwnedBit) == OwnedBit; }
	bool IsArray() const { return (Bits & ArrayBit) == ArrayBit; }
	T *GetPointer() const { return (T *)(Bits & ~(OwnedBit | ArrayBit)); }
	void SetOwned(bool Owned)
	{
		if (Owned)
			Bits |= OwnedBit;
		else
			Bits &= ~OwnedBit;
	}
	owned_pointer Exchange(T *NewPointer, bool Array)            // returns the old pointer
	{
		owned_pointer Old(*this);
		Bits = (uint32)NewPointer | OwnedBit;
		if (Array)
			Bits |= ArrayBit;
		return Old;
	}

private:
	enum { OwnedBit = 1, ArrayBit = 2 };

	T *Detach()
	{
		Bits &= ~(OwnedBit | ArrayBit);
		return (T *)Bits;
	}

	uint32 Bits;                                                 // 0x00
};

#endif
