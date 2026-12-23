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
		Next->Previous = Previous;
		Previous->Next = Next;
	}
	void Unlink()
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

	owner_list() : Count(0) {}
	~owner_list() { Clear(); }
	iterator Begin() const { return Head.Next; }
	iterator End() const { return iterator((owner_node<T> *)&Head); }
	uint32 GetCount() const { return Count; }
	bool IsEmpty() const { return Head.Previous == &Head; }
	iterator Append(T &Value);
	iterator Insert(iterator const &Before, T &Value);
	// Only a layer around Find: its place in the inlining budget shows that the original had one (0x17020 calls Find, 0x171a0 expands it but not Begin).
	iterator Search(void const *Wanted) const { return Find(Wanted); }
	iterator Last() const { return Head.Previous; }
	iterator Add(T &Value)
	{
		Append(Value);
		return Last();
	}
	iterator Find(void const *Wanted) const                     // the value is a pointer of some kind
	{
		for (iterator Position = Begin(); Position != End(); ++Position) {
			if ((*Position).GetPointer() == Wanted) {
				return Position;
			}
		}
		return End();
	}
	void Destroy(owner_node<T> *Node)
	{
		delete Node;
		--Count;
	}
	// The second layer is needed for the inlining budget of Remove (0x17c70 calls ??_Eskeleton and ??_Gskeleton).
	void Erase(owner_node<T> *Node) { Destroy(Node); }
	T Remove(iterator const &Position)
	{
		owner_node<T> *Node = Position.Node;
		T Value(Node->Value);
		if (Node != &Head) {
			Erase(Node);
		}
		return Value;
	}
	bool Contains(void const *Wanted) const { return Find(Wanted) != End(); }
	void Clear()
	{
		while (Head.Next != &Head)
			delete Head.Next;
		Count = 0;
	}

private:
	owner_node<T> Head;                                          // 0x00
	uint32 Count;                                                   // 0x0c
};

template <class T> typename owner_list<T>::iterator owner_list<T>::Append(T &Value)
{
	++Count;
	return new owner_node<T>(Head.Previous->Next, Head.Previous, Value);
}

template <class T> typename owner_list<T>::iterator owner_list<T>::Insert(iterator const &Before, T &Value)
{
	++Count;
	return new owner_node<T>(Before.Node->Previous->Next, Before.Node->Previous, Value);
}

#endif
