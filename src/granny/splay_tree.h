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

// What a node carries, as one object: its constructor is a layer of its own (0x31ac0 stores Left and Right after it has read and stored Key).
template <class K, class V> struct splay_pair {
	splay_pair(K const &NewKey, V const &NewValue) : Key(NewKey), Value(NewValue) {}

	K Key;                                                       // 0x00
	V Value;                                                     // 0x04
};

template <class K, class V> struct splay_node {
	enum side { LeftSide, RightSide, NoSide };

	splay_node(splay_node *NewParent, K const &NewKey, V const &NewValue) : Parent(NewParent), Left(0), Right(0), Pair(NewKey, NewValue) {}
	splay_node *GetParent() const { return Parent; }
	splay_node *GetLeft() const { return Left; }
	splay_node *GetRight() const { return Right; }
	void SetParent(splay_node *NewParent) { Parent = NewParent; }
	void SetLeft(splay_node *NewLeft) { Left = NewLeft; }
	void SetRight(splay_node *NewRight) { Right = NewRight; }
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
	int Locate(K const &Wanted, splay_node *&Place, compare<K> const &Compare)
	{
		splay_node *Nearest = Place;
		int Result = 0;
		Result = Find(Wanted, Nearest, Compare);
		Place = Nearest;
		return Result;
	}
	int Splay(K const &Wanted, splay_node *&Root, compare<K> const &Compare)
	{
		splay_node *Nearest = Root;
		int Result = 0;
		Result = FindAndSplay(Wanted, Nearest, Compare);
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
		if (GetLeft() != 0) {
			GetLeft()->SetParent(GetParent());
		}
		SetLeft(GetParent());
		TakePlaceOfParent(Side);
	}
	void RotateRight(side Side)
	{
		Parent->Left = Right;
		if (GetRight() != 0) {
			GetRight()->SetParent(GetParent());
		}
		SetRight(GetParent());
		TakePlaceOfParent(Side);
	}

	splay_node *Parent;                                          // 0x00
	splay_node *Left;                                            // 0x04
	splay_node *Right;                                           // 0x08
	splay_pair<K, V> Pair;                                       // 0x0c
};

// Finds the node with the key Wanted (0) or the last one on the way to its place (-1: the place is on the left, 1: on the right).
template <class K, class V> inline int splay_node<K, V>::Find(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare)
{
	Nearest = this;
	while (true) {
		int Result = Compare(Wanted, Nearest->Pair.Key);
		switch (Result) {
			case -1: {
				if (Nearest->Left != 0) {
					Nearest = Nearest->Left;
				} else {
					return -1;
				}
			} break;
			case 0: {
				return 0;
			} break;
			case 1: {
				if (Nearest->Right != 0) {
					Nearest = Nearest->Right;
				} else {
					return 1;
				}
			} break;
			default:
				break;
		}
	}
}

template <class K, class V> inline int splay_node<K, V>::FindAndSplay(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare)
{
	if (Nearest == 0) {
		Nearest = this;
	}
	int Result = Nearest->Find(Wanted, Nearest, Compare);
	while (Nearest->Parent != 0) {
		splay_node *Parent = Nearest->Parent;
		splay_node *Grandparent = Parent->Parent;
		if (Grandparent != 0) {
			side Side = NoSide;
			if (Grandparent->Parent != 0) {
				if (Grandparent->Parent->Left == Grandparent) {
					Side = LeftSide;
				} else {
					Side = RightSide;
				}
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
	bool operator==(splay_iterator const &Other) const { return Node == Other.Node; }
	bool operator!=(splay_iterator const &Other) const { return Node != Other.Node; }

	splay_node<K, V> *Node;                                      // 0x00
};

template <class K, class V> class splay_tree {
public:
	typedef splay_node<K, V> node;
	typedef splay_iterator<K, V> iterator;

	splay_tree(compare<K> const &NewCompare = compare<K>()) : Count(0), Root(0), Compare(NewCompare) {}
	~splay_tree()
	{
		while (Root) {
			Remove(Root);
		}
	}
	splay_tree &Remove(iterator const &Removed)                  // 0xe9f0
	{
		if (Root != 0 && Find(Removed.Node->Pair.Key) == 0) {
			node *Left = Root->GetLeft();
			node *Right = Root->GetRight();
			Root = 0;
			if (Left != 0) {
				Root = Left;
				Left->Parent = 0;
				if (Right != 0) {
					Root->Splay(Removed.Node->Pair.Key, Root, Compare);
					Root->Right = Right;
					Right->Parent = Root;
				}
			} else if (Right != 0) {
				Root = Right;
				Right->Parent = 0;
			}
			delete Removed.Node;
			--Count;
		}
		return *this;
	}
	iterator Set(K const &Key, V const &Value)                   // 0x31ac0
	{
		if (Root) {
			node *Nearest = 0;
			switch (Root->Locate(Key, Nearest, Compare)) {
				case -1:
					Nearest->Left = new node(Nearest, Key, Value);
					++Count;
					break;
				case 0:
					Nearest->Pair.Value = Value;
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
		Find(Key);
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
		if (Root != 0) {
			if (Find(Key) == 0) {
				Result = Root;
			}
		}
		return iterator(Result);
	}
	node *FindNode(K const &Key) { return Search(Key).Node; }
	iterator Begin() const { return Root ? Root->GetFirst() : 0; } // 0x3ba30
	iterator End() const { return iterator(0); }
	bool Get(K Key, V &Result)
	{
		iterator Found = Search(Key);
		if (Found != End()) {
			Result = Found->Pair.Value;
			return true;
		}
		return false;
	}
	bool Take(K Key, V &Result)                                  // looks the key up and removes it
	{
		iterator Found(FindNode(Key));
		if (Found != End()) {
			Result = Found->Pair.Value;
			Remove(Found);
			return true;
		}
		return false;
	}
	bool TakeFirst(V &Result)                                    // takes the first entry out
	{
		if ((uint32)Count > 0) {
			Result = Root->GetFirst()->Pair.Value;
			Remove(Begin());
			return true;
		}
		return false;
	}

	int Count;                                                   // 0x00
	node *Root;                                                  // 0x04
	compare<K> Compare;                                          // 0x08
};

#endif
