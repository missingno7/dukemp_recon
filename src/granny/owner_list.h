// A list like list<T> of list.h that adds at the end and takes over what the value owns: its nodes copy the value through a reference that is not const.
// All names are ours.
#ifndef GRANNY_OWNER_LIST_H
#define GRANNY_OWNER_LIST_H
#include "granny/granny_types.h"

template <class T> struct owner_node {                           // 12 bytes with a pointer as value
	owner_node();
	owner_node(owner_node *NewNext, owner_node *NewPrevious, T &NewValue);
	~owner_node();

	owner_node *Next;                                            // 0x00
	owner_node *Previous;                                        // 0x04
	T Value;                                                     // 0x08
};

template <class T> inline owner_node<T>::owner_node() : Next(this), Previous(this) {}

template <class T> inline owner_node<T>::owner_node(owner_node *NewNext, owner_node *NewPrevious, T &NewValue) : Next(NewNext), Previous(NewPrevious), Value(NewValue)
{
	Next->Previous = this;
	Previous->Next = this;
}

template <class T> inline owner_node<T>::~owner_node()
{
	owner_node *After = Next;
	owner_node *Before = Previous;
	After->Previous = Before;
	Before->Next = After;
}

// The ring of nodes with their number. It is a class of its own in the inlining budget: the destructor of owner_list costs nothing there, that of the ring does
// (0x18db0 calls ~owner_node in its first list only, 0x177b0 expands the vector deleting destructor at its end).
template <class T> struct owner_ring : owner_node<T> {           // 16 bytes
	owner_ring();
	~owner_ring();
	void Remove(owner_node<T> *Node);

	uint32 Count;                                                // 0x0c
};

template <class T> inline owner_ring<T>::owner_ring() : Count(0) {}

template <class T> inline owner_ring<T>::~owner_ring()
{
	while (Next != this)
		Remove(Next);
	Count = 0;
}

template <class T> inline void owner_ring<T>::Remove(owner_node<T> *Node) { delete Node; }

template <class T> class owner_list {                            // 16 bytes
public:
	class iterator {
	public:
		iterator() {}
		iterator(owner_node<T> *NewNode) : Node(NewNode) {}
		T &operator*() const { return Node->Value; }
		iterator &operator++() { return *this = iterator(Node->Next); } // assigns a new iterator: decides the registers of all loops in 0x18a60 and 0x19060
		bool operator!=(iterator const &Other) const { return Node != Other.Node; }
		bool operator==(iterator const &Other) const { return Node == Other.Node; }

		owner_node<T> *Node;
	};

	iterator Begin() const;
	// Another layer, around Begin: in every loop of Find the original calls Begin (0x18c30, 0x19060), but expands it where more of the budget is left (0x171a0).
	iterator GetFirst() const;
	iterator End() const;
	uint32 GetCount() const;
	bool IsEmpty() const;
	iterator Append(T &Value);
	iterator Insert(iterator const &Before, T &Value);
	// Only a layer around Find: its place in the inlining budget shows that the original had one (0x17020 calls Find, 0x171a0 expands it but not Begin).
	iterator Search(void const *Wanted) const;
	iterator Add(T &Value);
	iterator Find(void const *Wanted) const;                     // the value is a pointer of some kind
	void Erase(iterator const &Position);
	T Remove(iterator const &Position);
	bool Contains(void const *Wanted) const;

private:
	owner_ring<T> Ring;                                          // 0x00
};

template <class T> inline typename owner_list<T>::iterator owner_list<T>::Begin() const { return Ring.Next; }

template <class T> inline typename owner_list<T>::iterator owner_list<T>::GetFirst() const { return Begin(); }

template <class T> inline typename owner_list<T>::iterator owner_list<T>::End() const { return iterator((owner_node<T> *)&Ring); }

template <class T> inline uint32 owner_list<T>::GetCount() const { return Ring.Count; }

template <class T> inline bool owner_list<T>::IsEmpty() const { return Ring.Previous == (owner_node<T> const *)&Ring; }

template <class T> inline typename owner_list<T>::iterator owner_list<T>::Search(void const *Wanted) const { return Find(Wanted); }

template <class T> inline typename owner_list<T>::iterator owner_list<T>::Add(T &Value)
{
	Append(Value);
	return iterator(Ring.Previous);
}

template <class T> inline typename owner_list<T>::iterator owner_list<T>::Find(void const *Wanted) const
{
	for (iterator Position = GetFirst(); Position != End(); ++Position) {
		if ((*Position).GetPointer() == Wanted) {
			return Position;
		}
	}
	return End();
}

template <class T> inline void owner_list<T>::Erase(iterator const &Position)
{
	if (Position != End()) {
		delete Position.Node;
		--Ring.Count;
	}
}

template <class T> inline T owner_list<T>::Remove(iterator const &Position)
{
	T Value(*Position);
	Erase(Position);
	return Value;
}

template <class T> inline bool owner_list<T>::Contains(void const *Wanted) const { return Search(Wanted) != End(); }

template <class T> typename owner_list<T>::iterator owner_list<T>::Append(T &Value)
{
	++Ring.Count;
	return new owner_node<T>(Ring.Previous->Next, Ring.Previous, Value);
}

template <class T> typename owner_list<T>::iterator owner_list<T>::Insert(iterator const &Before, T &Value)
{
	++Ring.Count;
	return new owner_node<T>(Before.Node->Previous->Next, Before.Node->Previous, Value);
}

#endif
