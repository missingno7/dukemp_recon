// The owning pointers of the session's members (0x3b240 to 0x3bdb0), asked for here one by one.
// The lock at 0x178 of the session is that of a texture: 0x19b50 calls texture::Unload.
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
template class owned_pointer<read_lock<texture> >;
