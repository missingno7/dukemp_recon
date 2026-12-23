// The library's own doubly linked list (not the STL one: the sentinel is a node inside the object, nodes unlink themselves). The keys of a rst_track and the
// intersections of a session are the same template: 0x2cd50 and 0x3b000 (Insert), 0x2c270 and 0x3b090 (destructor). All names are ours.
#ifndef GRANNY_LIST_H
#define GRANNY_LIST_H

template <class T> struct list_node {
	list_node() : Next(this), Previous(this) {}
	list_node(list_node *After, T const &NewValue) : Next(After->Next), Previous(After), Value(NewValue)
	{
		Next->Previous = this;
		Previous->Next = this;
	}
	~list_node()
	{
		Next->Previous = Previous;
		Previous->Next = Next;
	}

	list_node *Next;                                             // 0x00
	list_node *Previous;                                         // 0x04
	T Value;                                                     // 0x08
};

template <class T> class list_iterator {
public:
	list_iterator(list_node<T> *NewNode) : Node(NewNode) {}
	list_node<T> *GetNode() const { return Node; }
	T &operator*() const { return Node->Value; }
	list_iterator &operator++() { Node = Node->Next; return *this; }
	bool operator==(list_iterator const &Other) const { return Node == Other.Node; }
	bool operator!=(list_iterator const &Other) const { return Node != Other.Node; }

private:
	list_node<T> *Node;
};

template <class T> class list {
public:
	typedef list_iterator<T> iterator;

	list() : Count(0) {}
	list(list const &Other) : Count(0) { *this = Other; }
	list &operator=(list const &Other)                           // adds the values of the other list
	{
		if (this != &Other) {
			for (iterator Position = Other.Begin(); Position != Other.End(); ++Position) {
				Append(*Position);
			}
		}
		return *this;
	}
	int GetCount() const { return Count; }
	void Remove(iterator Which)
	{
		if (Which != End()) {
			delete Which.GetNode();
			--Count;
		}
	}
	~list() { Clear(); }
	iterator Begin() const { return Head.Next; }
	iterator End() const { return (list_node<T> *)&Head; }
	bool Add(T Value) { return Insert(Value) != End(); }
	iterator Insert(T const &Value);
	iterator Append(T const &Value);
	iterator Insert(iterator const &Before, T const &Value);     // 0x3b000 for the intersections
	void Clear()
	{
		while (Head.Next != &Head)
			delete Head.Next;
		Count = 0;
	}

private:
	list_node<T> Head;                                           // 0x00
	int Count;                                                   // 0x0c with a pointer as value
};

template <class T> list_iterator<T> list<T>::Insert(T const &Value)
{
	++Count;
	return new list_node<T>(&Head, Value);
}

template <class T> list_iterator<T> list<T>::Append(T const &Value)
{
	++Count;
	return new list_node<T>(Head.Previous, Value);
}

template <class T> list_iterator<T> list<T>::Insert(iterator const &Before, T const &Value)
{
	++Count;
	return new list_node<T>(Before.GetNode()->Previous, Value);
}

#endif
