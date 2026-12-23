// granny.dll 0x16de0-0x17f60: what drives the affectors of a skeleton, two functions so far. File, class and member names are ours.
#include "granny/vector_types.h"
#include "granny/owned_pointer.h"

namespace cas { class animation_affector; }

// A list like list<T> of list.h that adds at the end and takes over what the value owns. The sentinel is the object itself.
template <class T> struct owner_list {
	struct iterator {
		iterator() {}
		void *Node;
	};
	bool IsEmpty() const { return Previous == (void const *)this; }
	iterator Append(T &Value);

	void *Next;                                                  // 0x00
	void *Previous;                                              // 0x04
	void *field_8;                                               // 0x08
	int Count;                                                   // 0x0c
};

class controller {
public:
	bool Add(owned_pointer<cas::animation_affector> &Affector);  // 0x16ff0

private:
	char field_0[0x10];                                          // 0x00
	owner_list<owned_pointer<cas::animation_affector> > Affectors;    // 0x10
};

bool controller::Add(owned_pointer<cas::animation_affector> &Affector)
{
	bool Result = false;
	Affectors.Append(Affector);
	if (!Affectors.IsEmpty()) {
		Result = true;
	}
	return Result;
}
