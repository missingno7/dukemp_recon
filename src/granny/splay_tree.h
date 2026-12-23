// The library's own map, a splay tree. All names are ours.
#ifndef GRANNY_SPLAY_TREE_H
#define GRANNY_SPLAY_TREE_H

template <class K> struct compare {
	int operator()(K const &A, K const &B) const
	{
		if (A < B)
			return -1;
		return A > B;
	}
};

template <class K, class V> struct splay_node {
	enum side { LeftSide, RightSide, NoSide };

	splay_node(splay_node *NewParent, K const &NewKey, V const &NewValue) : Parent(NewParent), Left(0), Right(0), Key(NewKey), Value(NewValue) {}
	int Find(K const &Wanted, splay_node *&Nearest, compare<K> const &Compare);
	void RotateLeft(side Side);
	void RotateRight(side Side);
	int Splay(K const &Wanted, splay_node *&Root, compare<K> const &Compare);

	splay_node *Parent;                                          // 0x00
	splay_node *Left;                                            // 0x04
	splay_node *Right;                                           // 0x08
	K Key;                                                       // 0x0c
	V Value;                                                     // 0x10
};

template <class K, class V> class splay_tree {
public:
	typedef splay_node<K, V> node;

	splay_tree(compare<K> const &NewCompare = compare<K>()) : Count(0), Root(0), Compare(NewCompare) {}
	~splay_tree();
	node *Set(K const &Key, V const &Value);
	int Find(K const &Key);
	bool Get(K Key, V &Result)
	{
		if (Root && Find(Key) == 0 && Root) {
			Result = Root->Value;
			return true;
		}
		return false;
	}

	int Count;                                                   // 0x00
	node *Root;                                                  // 0x04
	compare<K> Compare;                                          // 0x08
};

#endif
