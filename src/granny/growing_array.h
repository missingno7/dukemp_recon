// The library's array that grows by doubling. All names are ours.
#ifndef GRANNY_GROWING_ARRAY_H
#define GRANNY_GROWING_ARRAY_H
#include "granny/granny_types.h"

template <class T> class growing_array {                         // 12 bytes
public:
	growing_array() : Count(0), Capacity(0), Data(0) {}
	~growing_array()
	{
		for (uint32 Index = 0; Index < Count; ++Index) {
			Data[Index].~T();
		}
		delete (void *)Data;
	}
	uint32 GetCount() const { return Count; }
	T &operator[](uint32 Index) { return Data[Index]; }
	T const &operator[](uint32 Index) const { return Data[Index]; }
	T *Begin() { return Data; }
	T *End() { return Data + Count; }

private:
	uint32 Count;                                                // 0x00
	uint32 Capacity;                                             // 0x04
	T *Data;                                                     // 0x08, only the first Count elements are constructed
};

#endif
