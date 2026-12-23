// An object without functions. The pair of state_dirs.h at 0x15e350 stands behind the strings of actor_proj_base_e.cpp and in front of the data of
// actor_proj_bullet_e.cpp, which has its own pair (0x15e35c), so it belongs to neither (PROVEN). The Rich header counts two C++ objects more than we have files.
// If the file had functions, the linker removed them all. File name ours.
#include "game/state_dirs.h"
