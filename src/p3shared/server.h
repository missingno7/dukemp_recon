// The process that owns an entity (entity_t::server), as far as p3shared reads it. The class name comes from the debug information
// of pmd.dll; the member is ours (game/game.h has the same class for duke_base).
#ifndef P3SHARED_SERVER_H
#define P3SHARED_SERVER_H

#include "p3/p3_entities.h"
#include "p3/p3_process.h"

class entity_proc_t : public vprocess_t {
public:
	char unk_c8[0x3e0 - 0xc8];
	world_e *world;  // 0x3e0
};

#endif
