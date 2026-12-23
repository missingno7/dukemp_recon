// new and delete at a given place, without <new>: rend_if.cpp defines its own.
#ifndef PORT_NEW_H
#define PORT_NEW_H
inline void *operator new(size_t, void *p) throw() { return p; }
#endif
