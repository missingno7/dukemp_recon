// The library's own dynamic array: a count and a block from new[]. All names are ours.
#ifndef GRANNY_ARRAY_H
#define GRANNY_ARRAY_H
#include "granny/granny_types.h"

void MemoryCopy(void *To, void const *From, uint32 Size);        // 0x2fed0
void MemorySet(void *To, uint8 Value, uint32 Size);              // 0x2f550

template <class T> class array {                                 // 8 bytes
public:
	array(uint32 NewCount = 0, bool Construct = true) : Count(0), Data(0) { Allocate(NewCount, Construct); }
	array(array const &Other) : Count(0), Data(0) { *this = Other; }
	~array() { delete[] Data; }
	void operator=(array const &Other)
	{
		if (this != &Other) {
			if (Count != Other.Count) {
				Allocate(Other.Count, false);
			}
			MemoryCopy(Data, Other.Data, Other.Count * sizeof(T));
		}
	}
	uint32 GetCount() const { return Count; }
	T &operator[](uint32 Index) { return Data[Index]; }
	T const &operator[](uint32 Index) const { return Data[Index]; }
	void Fill(T const &Value)
	{
		uint32 FillCount = Count;
		T *To = Data;
		for (uint32 Index = 0; Index < FillCount; ++Index) {
			To[Index] = Value;
		}
	}
	T *Begin() { return Data; }
	T const *Begin() const { return Data; }
	T *End() { return Data + Count; }
	void Allocate(uint32 NewCount, bool Construct = true)        // drops the old elements
	{
		delete[] Data;
		Data = 0;
		Count = 0;
		Resize(NewCount, Construct);
	}
	void Resize(uint32 NewCount, bool Construct);                // keeps as many old elements as fit, bit by bit

private:
	uint32 Count;                                                // 0x00
	T *Data;                                                     // 0x04
};

template <class T> inline void array<T>::Resize(uint32 NewCount, bool Construct)
{
	T *NewData = 0;
	if (NewCount > 0) {
		if (Construct) {
			NewData = new T[NewCount];
		} else {
			NewData = (T *)new uint8[NewCount * sizeof(T)];
		}
		if (Count > 0) {
			uint32 CopyCount = Count < NewCount ? Count : NewCount;
			MemoryCopy(NewData, Data, CopyCount * sizeof(T));
		}
	}
	delete[] Data;
	Data = NewData;
	Count = NewCount;
}

#endif
