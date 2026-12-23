// The library's array that grows by doubling. All names are ours.
#ifndef GRANNY_GROWING_ARRAY_H
#define GRANNY_GROWING_ARRAY_H
#include <new.h>
#include "granny/granny_types.h"

template <class T> inline void DestroyAt(T &Element) { Element.~T(); }
template <class T> inline void ConstructAt(T *To, T const &From) { new (To) T(From); }

template <class T> class growing_array {                         // 12 bytes
public:
	growing_array() : Count(0), Capacity(0), Data(0) {}
	growing_array(uint32 NewCount, T const &Default) : Count(0), Capacity(0), Data(0) { SetCount(NewCount, Default); }
	growing_array(growing_array const &Other) : Count(0), Capacity(0), Data(0) { operator=(Other); }
	~growing_array()
	{
		for (uint32 Index = 0; Index < Count; ++Index) {
			Data[Index].~T();
		}
		delete (void *)Data;
	}
	growing_array &operator=(growing_array const &Other)
	{
		if (this != &Other) {
			Restart(Other);
			for (T const *Element = Other.Begin(); Element != Other.End(); ++Element)
				Append(*Element);
		}
		return *this;
	}
	uint32 GetCount() const { return Count; }
	T &operator[](uint32 Index) { return Data[Index]; }
	T const &operator[](uint32 Index) const { return Data[Index]; }
	T *Begin() { return Data; }
	T const *Begin() const { return Data; }
	T *End() { return Data + GetCount(); }
	T const *End() const { return Data + GetCount(); }
	T &Last()
	{
		uint32 Index = GetCount() - 1;
		return Data[Index];
	}
	void Restart(growing_array const &Other)                     // destroys all elements and makes room for those of the other array
	{
		for (uint32 Index = 0; Index < Count; ++Index)
			DestroyAt(Data[Index]);
		Count = 0;
		Reserve(Other.GetCount());
	}
	T &Append(T const &Element)                                  // returns the new element
	{
		Reserve(GetCount() + 1);
		ConstructAt(Data + Count, Element);
		return Data[Count++];
	}
	growing_array &SetCount(uint32 NewCount, T const &Default = T())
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
	void Reserve(uint32 Needed)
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
	void SetCapacity(uint32 NewCapacity)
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

private:
	uint32 Count;                                                // 0x00
	uint32 Capacity;                                             // 0x04
	T *Data;                                                     // 0x08, only the first Count elements are constructed
};

#endif
