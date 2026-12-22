// Shared by the accessors of the property kinds (ev_*.cpp). Macro names are ours.
#include "p3/p3_evalue.h"
#include "p3/p3_system.h"

// Address of element idx of the property: in place, or behind a pointer for a growing table (type_flags & 2).
#define EV_FIND(T, p) \
	if (def->type_flags & 2) \
		p = (T)(*(char **)((char *)obj + def->offs) + idx * def->evalue_size); \
	else \
		p = (T)((char *)obj + def->offs + idx * def->evalue_size)

// Address of the whole table.
#define EV_FIND_BASE(T, p) \
	if (def->type_flags & 2) \
		p = *(T *)((char *)obj + def->offs); \
	else \
		p = (T)((char *)obj + def->offs)

// Marks the property as set.
#define EV_CHANGED() \
	if (def->offs_flags >= 0) \
		*((unsigned char *)obj + def->offs_flags) |= 6
