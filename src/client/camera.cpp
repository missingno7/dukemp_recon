// client.dll, first object of the link (file name ours). The linker removed all functions of this file because nothing refers to them.
// They used one import of p3shared.dll, one of the C runtime and floating point (docs/linking.md). Nothing else is known about them.
#include "p3/p3_defs.h"

// Read by no code that is left. The executable registers a variable of the same name.
cvar_t r_screen_size = { "r_screen_size", "1.0", 1, 0, true };
