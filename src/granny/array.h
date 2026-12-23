// The library's own dynamic array: a count and a block from new[]. All names are ours.
#ifndef GRANNY_ARRAY_H
#define GRANNY_ARRAY_H
#include "granny/granny_types.h"

void MemoryCopy(void *To, void const *From, uint32 Size);        // 0x2fed0
void MemorySet(void *To, uint8 Value, uint32 Size);              // 0x2f550

template <class T> class array {                                 // 8 bytes
public:
	array(uint32 NewCount = 0, bool Construct = true);
	array(array const &Other);
	~array();
	void operator=(array const &Other);
	uint32 GetCount() const;
	T &operator[](uint32 Index);
	T const &operator[](uint32 Index) const;
	void Fill(T const &Value);
	T *Begin();
	T const *Begin() const;
	T *End();
	void Allocate(uint32 NewCount, bool Construct = true);        // drops the old elements
	void Resize(uint32 NewCount, bool Construct);                // keeps as many old elements as fit, bit by bit

private:
	uint32 Count;                                                // 0x00
	T *Data;                                                     // 0x04
};

template <class T> inline array<T>::array(uint32 NewCount, bool Construct) : Count(0), Data(0) { Allocate(NewCount, Construct); }

template <class T> inline array<T>::array(array const &Other) : Count(0), Data(0) { *this = Other; }

template <class T> inline array<T>::~array() { delete[] Data; }

template <class T> inline void array<T>::operator=(array const &Other)
{
	if (this != &Other) {
		if (GetCount() != Other.GetCount()) {
			Allocate(Other.Count, false);
		}
		uint32 Number = Other.GetCount();
		MemoryCopy(Data, Other.Data, Number * sizeof(T));
	}
}

template <class T> inline uint32 array<T>::GetCount() const { return Count; }

template <class T> inline T &array<T>::operator[](uint32 Index) { return Data[Index]; }

template <class T> inline T const &array<T>::operator[](uint32 Index) const { return Data[Index]; }

template <class T> inline void array<T>::Fill(T const &Value)
{
	for (uint32 Index = 0; Index < Count; ++Index) {
		Data[Index] = Value;
	}
}

template <class T> inline T *array<T>::Begin() { return Data; }

template <class T> inline T const *array<T>::Begin() const { return Data; }

template <class T> inline T *array<T>::End() { return Data + Count; }

template <class T> inline void array<T>::Allocate(uint32 NewCount, bool Construct)
{
	delete[] Data;
	Data = 0;
	Count = 0;
	Resize(NewCount, Construct);
}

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
