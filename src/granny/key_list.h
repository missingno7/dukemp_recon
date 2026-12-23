// The list of keys of a rst_controller track: owner_list of owner_list.h with a copy constructor. In the original it is likely the same template (HYPOTHESIS).
// Kept apart because owner_list.h belongs to other work. All names are ours.
#ifndef GRANNY_KEY_LIST_H
#define GRANNY_KEY_LIST_H
#include "granny/owner_list.h"

template <class T> class key_list {                              // 16 bytes without the value
public:
	typedef typename owner_list<T>::iterator iterator;

	key_list() : Count(0) {}
	key_list(key_list const &Other) : Count(0) { *this = Other; }
	~key_list() { Clear(); }
	key_list &operator=(key_list const &Other)                   // adds the keys of the other list
	{
		if (this != &Other) {
			for (iterator Position = Other.Begin(); Position != Other.End(); ++Position) {
				Append(*Position);
			}
		}
		return *this;
	}
	iterator Begin() const { return Head.Next; }
	iterator End() const { return iterator((owner_node<T> *)&Head); }
	uint32 GetCount() const { return Count; }
	iterator Append(T &Value);
	iterator Insert(iterator const &Before, T &Value);
	void Clear()
	{
		while (Head.Next != &Head)
			delete Head.Next;
		Count = 0;
	}

private:
	owner_node<T> Head;                                          // 0x00
	uint32 Count;                                                // 0x4c with a rst_key
};

template <class T> typename key_list<T>::iterator key_list<T>::Append(T &Value)
{
	++Count;
	return new owner_node<T>(Head.Previous->Next, Head.Previous, Value);
}

template <class T> typename key_list<T>::iterator key_list<T>::Insert(iterator const &Before, T &Value)
{
	++Count;
	return new owner_node<T>(Before.Node->Previous->Next, Before.Node->Previous, Value);
}

#endif
