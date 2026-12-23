// The library's array that grows by doubling. All names are ours.
#ifndef GRANNY_GROWING_ARRAY_H
#define GRANNY_GROWING_ARRAY_H
#include <new.h>
#include "granny/granny_types.h"

template <class T> class growing_array {                         // 12 bytes
public:
	growing_array();
	growing_array(uint32 NewCount, T const &Default);
	growing_array(growing_array const &Other);
	~growing_array();
	growing_array &operator=(growing_array const &Other);
	uint32 GetCount() const;
	T &operator[](uint32 Index);
	T const &operator[](uint32 Index) const;
	T *Begin();
	T const *Begin() const;
	T *End();
	T const *End() const;
	T &Last();
	void Restart(growing_array const &Other);                     // destroys all elements and makes room for those of the other array
	T &Append(T const &Element);                                  // returns the new element
	growing_array &SetCount(uint32 NewCount, T const &Default = T());
	void Reserve(uint32 Needed);
	static void ConstructAt(T *To, T const &From);
	static void DestroyAt(T &Element);
	void SetCapacity(uint32 NewCapacity);

private:
	uint32 Count;                                                // 0x00
	uint32 Capacity;                                             // 0x04
	T *Data;                                                     // 0x08, only the first Count elements are constructed
};

template <class T> inline growing_array<T>::growing_array() : Count(0), Capacity(0), Data(0) {}

template <class T> inline growing_array<T>::growing_array(uint32 NewCount, T const &Default) : Count(0), Capacity(0), Data(0) { SetCount(NewCount, Default); }

template <class T> inline growing_array<T>::growing_array(growing_array const &Other) : Count(0), Capacity(0), Data(0) { operator=(Other); }

template <class T> inline growing_array<T>::~growing_array()
{
	for (uint32 Index = 0; Index < Count; ++Index) {
		Data[Index].~T();
	}
	delete (void *)Data;
}

template <class T> inline growing_array<T> &growing_array<T>::operator=(growing_array const &Other)
{
	if (this != &Other) {
		Restart(Other);
		for (T const *Element = Other.Begin(); Element != Other.End(); ++Element)
			Append(*Element);
	}
	return *this;
}

template <class T> inline uint32 growing_array<T>::GetCount() const { return Count; }

template <class T> inline T &growing_array<T>::operator[](uint32 Index) { return Data[Index]; }

template <class T> inline T const &growing_array<T>::operator[](uint32 Index) const { return Data[Index]; }

template <class T> inline T *growing_array<T>::Begin() { return Data; }

template <class T> inline T const *growing_array<T>::Begin() const { return Data; }

template <class T> inline T *growing_array<T>::End() { return Data + GetCount(); }

template <class T> inline T const *growing_array<T>::End() const { return Data + GetCount(); }

template <class T> inline T &growing_array<T>::Last()
{
	uint32 Index = GetCount() - 1;
	return Data[Index];
}

template <class T> inline void growing_array<T>::Restart(growing_array const &Other)
{
	for (uint32 Index = 0; Index < Count; ++Index)
		DestroyAt(Data[Index]);
	Count = 0;
	Reserve(Other.GetCount());
}

template <class T> inline T &growing_array<T>::Append(T const &Element)
{
	Reserve(GetCount() + 1);
	ConstructAt(Data + Count, Element);
	return Data[Count++];
}

template <class T> inline growing_array<T> &growing_array<T>::SetCount(uint32 NewCount, T const &Default)
{
	if (Count != NewCount) {
		if (Count > NewCount) {
			Reserve(NewCount);
			for (uint32 Index = NewCount; Index < Count; ++Index) {
				DestroyAt(Data[Index]);
			}
		} else {
			Reserve(NewCount);
			for (uint32 Index = Count; Index < NewCount; ++Index) {
				ConstructAt(Data + Index, Default);
			}
		}
		Count = NewCount;
	}
	return *this;
}

template <class T> inline void growing_array<T>::Reserve(uint32 Needed)
{
	if (Needed > Capacity) {
		uint32 NewCapacity = Capacity != 0 ? Capacity + Capacity : 8; // 97 inline units or more: ReadBones 0x2c770 calls the second Reserve
		if (Needed <= NewCapacity) {
			SetCapacity(NewCapacity);
		} else {
			SetCapacity(Needed);
		}
	}
}

template <class T> inline void growing_array<T>::SetCapacity(uint32 NewCapacity)
{
	if (Capacity != NewCapacity) {
		T *OldData = Data;
		if (NewCapacity == 0) {
			Data = 0;
		} else {
			uint32 Size = NewCapacity * sizeof(T);
			Data = (T *)new uint8[Size];
		}
		uint32 KeptCount = NewCapacity;
		if (KeptCount > Count) {
			KeptCount = Count;
		}
		for (uint32 Index = 0; Index < KeptCount; ++Index) {
			ConstructAt(Data + Index, OldData[Index]);
		}
		for (uint32 Old = 0; Old < Count; ++Old) {
			DestroyAt(OldData[Old]);
		}
		delete (void *)OldData;
		Capacity = NewCapacity;
	}
}

template <class T> inline void growing_array<T>::ConstructAt(T *To, T const &From)
{
	T const &Source = From;                                      // no code, but part of the inlining budget: ReadBones 0x2c770 calls the constructors it calls in the original
	new (To) T(Source);
}

template <class T> inline void growing_array<T>::DestroyAt(T &Element) { Element.~T(); }

#endif
