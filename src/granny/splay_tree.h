// The library's own map, a splay tree. All names are ours.
#ifndef GRANNY_SPLAY_TREE_H
#define GRANNY_SPLAY_TREE_H

template <class K> struct compare {
	int operator()(K const &A, K const &B) const
	{
		if (A < B) {
			return -1;
		} else if (A > B) {
			return 1;
		} else {
			return 0;
		}
	}
};

template <class K, class V> struct splay_node {
	enum side { LeftSide, RightSide, NoSide };

	splay_node(splay_node *NewParent, K const &NewKey, V const &NewValue) : Parent(NewParent), Left(0), Right(0), Key(NewKey), Value(NewValue) {}
	splay_node *GetFirst()
	{
		splay_node *Result = this;
		while (Result->Left) {
			Result = Result->Left;
		}
		return Result;
	}
	int Find(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare);
	int FindAndSplay(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare);
	int Splay(K const &Wanted, splay_node *&Root, compare<K> const &Compare)
	{
		splay_node *Nearest = Root;
		int Result = FindAndSplay(Wanted, Nearest, Compare);
		Root = Nearest;
		return Result;
	}
	void TakePlaceOfParent(side Side)
	{
		splay_node *Grandparent = Parent->Parent;
		Parent->Parent = this;
		Parent = Grandparent;
		switch (Side) {
			case LeftSide:
				Parent->Left = this;
				break;
			case RightSide:
				Parent->Right = this;
				break;
		}
	}
	void RotateLeft(side Side)
	{
		Parent->Right = Left;
		if (Left) {
			Left->Parent = Parent;
		}
		Left = Parent;
		TakePlaceOfParent(Side);
	}
	void RotateRight(side Side)
	{
		Parent->Left = Right;
		if (Right) {
			Right->Parent = Parent;
		}
		Right = Parent;
		TakePlaceOfParent(Side);
	}

	splay_node *Parent;                                          // 0x00
	splay_node *Left;                                            // 0x04
	splay_node *Right;                                           // 0x08
	K Key;                                                       // 0x0c
	V Value;                                                     // 0x10
};

// Finds the node with the key Wanted (0) or the last one on the way to its place (-1: the place is on the left, 1: on the right).
template <class K, class V> inline int splay_node<K, V>::Find(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare)
{
	Nearest = this;
	while (true) {
		switch (Compare(Wanted, Nearest->Key)) {
			case -1:
				if (Nearest->Left) {
					Nearest = Nearest->Left;
				} else {
					return -1;
				}
				break;
			case 0:
				return 0;
			case 1:
				if (Nearest->Right) {
					Nearest = Nearest->Right;
				} else {
					return 1;
				}
				break;
		}
	}
}

template <class K, class V> inline int splay_node<K, V>::FindAndSplay(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare)
{
	if (!Nearest) {
		Nearest = this;
	}
	int Result = Nearest->Find(Wanted, Nearest, Compare);
	while (Nearest->Parent) {
		splay_node *Parent = Nearest->Parent;
		splay_node *Grandparent = Parent->Parent;
		if (Grandparent) {
			side Side = NoSide;
			if (Grandparent->Parent) {
				Side = Grandparent->Parent->Left == Grandparent ? LeftSide : RightSide;
			}
			if (Grandparent->Left == Parent) {
				if (Parent->Left == Nearest) {
					Nearest->RotateRight(LeftSide);
					Nearest->RotateRight(Side);
				} else {
					Nearest->RotateLeft(LeftSide);
					Nearest->RotateRight(Side);
				}
			} else {
				if (Parent->Left == Nearest) {
					Nearest->RotateRight(RightSide);
					Nearest->RotateLeft(Side);
				} else {
					Nearest->RotateLeft(RightSide);
					Nearest->RotateLeft(Side);
				}
			}
		} else {
			if (Parent->Left == Nearest) {
				Nearest->RotateRight(NoSide);
			} else {
				Nearest->RotateLeft(NoSide);
			}
		}
	}
	return Result;
}

template <class K, class V> struct splay_iterator {             // one node, or 0; our name
	splay_iterator(splay_node<K, V> *NewNode) : Node(NewNode) {}
	splay_node<K, V> *operator->() const { return Node; }
	bool operator!=(splay_iterator const &Other) const { return Node != Other.Node; }

	splay_node<K, V> *Node;                                      // 0x00
};

template <class K, class V> class splay_tree {
public:
	typedef splay_node<K, V> node;
	typedef splay_iterator<K, V> iterator;

	splay_tree(compare<K> const &NewCompare = compare<K>()) : Count(0), Root(0), Compare(NewCompare) {}
	// Near inside 0x31640: the second search inlines one rotation more than the original (same cause as FindAndSplay 0x3c090).
	~splay_tree()
	{
		while (Root) {
			node *Removed = Root;
			Remove(Removed);
		}
	}
	splay_tree &Remove(node *const &Removed)                     // 0xe9f0, near by inline budget
	{
		if (Root && Root->Splay(Removed->Key, Root, Compare) == 0) {
			node *Left = Root->Left;
			node *Right = Root->Right;
			Root = 0;
			if (Left) {
				Root = Left;
				Left->Parent = 0;
				if (Right) {
					Root->Splay(Removed->Key, Root, Compare);
					Root->Right = Right;
					Right->Parent = Root;
				}
			} else if (Right) {
				Root = Right;
				Right->Parent = 0;
			}
			delete Removed;
			--Count;
		}
		return *this;
	}
	iterator Set(K const &Key, V const &Value)                   // 0x31ac0, near by inline budget: the original calls node::Find
	{
		if (Root) {
			node *Nearest = 0;
			switch (Root->Find(Key, Nearest, Compare)) {
				case -1:
					Nearest->Left = new node(Nearest, Key, Value);
					++Count;
					break;
				case 0:
					Nearest->Value = Value;
					break;
				case 1:
					Nearest->Right = new node(Nearest, Key, Value);
					++Count;
					break;
			}
		} else {
			Root = new node(0, Key, Value);
			++Count;
		}
		Root->Splay(Key, Root, Compare);
		return Root;
	}
	int Find(K const &Key)                                       // 0x3bf20
	{
		int Result = Root->Splay(Key, Root, Compare);
		return Result;
	}
	iterator Search(K const &Key)                                // 0x3b930; End() if there is no such key
	{
		node *Result = 0;
		if (Root) {
			if (Find(Key) == 0) {
				Result = Root;
			}
		}
		return iterator(Result);
	}
	iterator Begin() const { return Root ? Root->GetFirst() : 0; } // 0x3ba30
	iterator End() const { return iterator(0); }
	bool Get(K Key, V &Result)
	{
		iterator Found = Search(Key);
		if (Found != End()) {
			Result = Found->Value;
			return true;
		}
		return false;
	}

	int Count;                                                   // 0x00
	node *Root;                                                  // 0x04
	compare<K> Compare;                                          // 0x08
};

#endif
