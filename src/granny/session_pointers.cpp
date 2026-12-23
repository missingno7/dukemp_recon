// The owning pointers of the session's members (0x3b240 to 0x3bdb0). The session class is not written yet, so the instantiations
// that its constructor (0x38540) and the functions around it emit are asked for here. Which lock class 0x19b50 destroys is a
// HYPOTHESIS by analogy with 0x19060 (both drop a lock and a reference).
#include "granny/controller.h"
#include "granny/counted.h"
#include "granny/mesh.h"
#include "granny/rst_controller.h"
#include "granny/texture_store.h"

template class owned_pointer<controller>;
template class owned_pointer<collection<mesh> >;
template class owned_pointer<collection<texture> >;
template class owned_pointer<collection<cas::rst_controller> >;
template class owned_pointer<read_lock<mesh> >;
template class owned_pointer<read_lock<cas::rst_controller> >;
