// Class name of the particle entity. The same pointer follows the header data of 18 objects of the original, unused in most (e.g. 0x15b320, 0x15e73c,
// 0x179300), so it was a static object of a header, probably the one of particles_e: get_classname (0xd22b0) reads the copy at 0x16fee8. Names are ours.
#ifndef GAME_PARTICLES_CLASS_H
#define GAME_PARTICLES_CLASS_H

static const char *particles_classname = "particles";

#endif
