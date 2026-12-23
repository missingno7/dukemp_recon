// List of objects that belong to another one, with its own memory for the nodes. A template, because the original has one destructor for
// every kind of element (0x50710, 0x8b190); all names are ours.
#ifndef GAME_OBJECT_LIST_H
#define GAME_OBJECT_LIST_H
#include "p3/p3_containers.h"

template <class T> struct object_list_t {	// size 0x2c
	vptrlist_t list;	// 0x0
	bmem_manager mm;	// 0x14
	vptrlist_t::node_t *pos;	// 0x28, position of the running loop
	T *get_first() { pos = list.get_first(); if (pos) return (T *)list.get_ptr(pos); return 0; }	// existence and name inferred
};

#endif
