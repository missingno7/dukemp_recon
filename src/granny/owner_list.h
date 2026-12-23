// A list like list<T> of list.h that adds at the end and takes over what the value owns: its nodes copy the value through a reference that is not const.
// All names are ours.
#ifndef GRANNY_OWNER_LIST_H
#define GRANNY_OWNER_LIST_H
#include "granny/granny_types.h"

template <class T> struct owner_node {                           // 12 bytes with a pointer as value
	owner_node() : Next(this), Previous(this) {}
	owner_node(owner_node *NewNext, owner_node *NewPrevious, T &NewValue) : Next(NewNext), Previous(NewPrevious), Value(NewValue)
	{
		Next->Previous = this;
		Previous->Next = this;
	}
	~owner_node()
	{
		owner_node *After = Next;
		owner_node *Before = Previous;
		After->Previous = Before;
		Before->Next = After;
	}

	owner_node *Next;                                            // 0x00
	owner_node *Previous;                                        // 0x04
	T Value;                                                     // 0x08
};

// The ring of nodes with their number. It is a class of its own in the inlining budget: the destructor of owner_list costs nothing there, that of the ring does
// (0x18db0 calls ~owner_node in its first list only, 0x177b0 expands the vector deleting destructor at its end).
template <class T> struct owner_ring : owner_node<T> {           // 16 bytes
	owner_ring() : Count(0) {}
	~owner_ring()
	{
		while (Next != this)
			Remove(Next);
		Count = 0;
	}
	void Remove(owner_node<T> *Node) { delete Node; }

	uint32 Count;                                                // 0x0c
};

template <class T> class owner_list {                            // 16 bytes
public:
	class iterator {
	public:
		iterator() {}
		iterator(owner_node<T> *NewNode) : Node(NewNode) {}
		T &operator*() const { return Node->Value; }
		iterator &operator++() { Node = Node->Next; return *this; }
		bool operator!=(iterator const &Other) const { return Node != Other.Node; }
		bool operator==(iterator const &Other) const { return Node == Other.Node; }

		owner_node<T> *Node;
	};

	iterator Begin() const { return Ring.Next; }
	// Another layer, around Begin: in every loop of Find the original calls Begin (0x18c30, 0x19060), but expands it where more of the budget is left (0x171a0).
	iterator GetFirst() const { return Begin(); }
	iterator End() const { return iterator((owner_node<T> *)&Ring); }
	uint32 GetCount() const { return Ring.Count; }
	bool IsEmpty() const { return Ring.Previous == (owner_node<T> const *)&Ring; }
	iterator Append(T &Value);
	iterator Insert(iterator const &Before, T &Value);
	// Only a layer around Find: its place in the inlining budget shows that the original had one (0x17020 calls Find, 0x171a0 expands it but not Begin).
	iterator Search(void const *Wanted) const { return Find(Wanted); }
	iterator Add(T &Value)
	{
		Append(Value);
		return iterator(Ring.Previous);
	}
	iterator Find(void const *Wanted) const                     // the value is a pointer of some kind
	{
		for (iterator Position = GetFirst(); Position != End(); ++Position) {
			if ((*Position).GetPointer() == Wanted) {
				return Position;
			}
		}
		return End();
	}
	void Erase(iterator const &Position)
	{
		if (Position != End()) {
			delete Position.Node;
			--Ring.Count;
		}
	}
	T Remove(iterator const &Position)
	{
		T Value(*Position);
		Erase(Position);
		return Value;
	}
	bool Contains(void const *Wanted) const { return Search(Wanted) != End(); }

private:
	owner_ring<T> Ring;                                          // 0x00
};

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
