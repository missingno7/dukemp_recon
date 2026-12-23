// granny 0x31ac0 (Set), 0x3b930 (Look), 0x3ba30 (Begin), 0x31860 (WriteMemory): drafts, the statements agree with the original, the inline expansion does not. In 0x31ac0 the original calls node::Find (ours is expanded: 141 units of 1000/5), in 0x31860 it calls node::Splay. So Find is about 60 units bigger than ours, or the iterator has more small inline members (more sites). See near/0x3c090.cpp.
#include "granny/call_log.h"

template <class K, class V> class splay_iterator {
public:
	splay_iterator(splay_node<K, V> *NewNode = 0) : Node(NewNode) {}
	K const &GetKey() const { return Node->Key; }
	V &operator*() const { return Node->Value; }
	bool IsValid() const { return Node != 0; }

private:
	splay_node<K, V> *Node;
};

template <class K, class V> class splay_tree {
public:
	typedef splay_node<K, V> node;
	typedef splay_iterator<K, V> iterator;

	splay_tree(compare<K> const &NewCompare = compare<K>()) : Count(0), Root(0), Compare(NewCompare) {}
	~splay_tree();
	iterator Begin();
	iterator Set(K const &Key, V const &Value);
	iterator Look(K const &Key)
	{
		node *Result = 0;
		if (Root && Root->Splay(Key, Root, Compare) == 0) {
			Result = Root;
		}
		return Result;
	}
	int Find(K const &Key) { return Root->Splay(Key, Root, Compare); }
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

template <class K, class V> inline splay_iterator<K, V> splay_tree<K, V>::Begin()
{
	node *Result = 0;
	if (Root) {
		Result = Root->GetFirst();
	}
	return Result;
}

template <class K, class V> inline splay_iterator<K, V> splay_tree<K, V>::Set(K const &Key, V const &Value)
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

uint32 call_log::WriteMemory(uint32 Size, void const *Memory)
{
	splay_tree<void const *, uint32>::iterator Known = Memories.Look(Memory);
	if (!Known.IsValid()) {
		Known = Memories.Set(Memory, MemoryUsed);
		MemoryUsed += Size;
	}
	uint32 Place = *Known;
	if (File && Detailed) {
		for (uint32 Index = 0; Index < Size; ++Index) {
			fprintf(File, "                  %s[%d] = 0x%x;\n", MemoryName, Place + Index, ((uint8 const *)Memory)[Index]);
		}
	}
	return Place;
}
