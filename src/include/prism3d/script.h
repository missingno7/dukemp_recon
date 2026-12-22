#ifndef PRISM3D_SCRIPT_H
#define PRISM3D_SCRIPT_H
// Entity classes. Names: export table; signatures: bodies and callers.
#include "prism3d/prism3d.h"

P3_EXPORT void script_init();
P3_EXPORT void script_link_dlls(const char *dir, bool client);
P3_EXPORT void script_delete_db();

#endif
