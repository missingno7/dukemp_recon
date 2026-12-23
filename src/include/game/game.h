// Common declarations of the game module (duke_base.dll). File name and everything marked "ours" is not original.
#ifndef GAME_GAME_H
#define GAME_GAME_H
#include "plugins/basedefs.h"	// operator new and delete: the first inline functions of every object (place of the copy at 0x1120)
#include "game/entities.h"
#include "p3/p3_evalue.h"
#include "p3/if_mm.h"
#include "p3/if_vfs.h"
#include "p3/p3_process.h"

// The process that owns an entity (entity_t::server). STRONG: its doubles at 0x38 and 0x40 are read as frame time and time, the place
// of vprocess_t::loc_tdelta and loc_time. The class itself is only known by name; move to p3_process.h once proven.
class entity_proc_t : public vprocess_t {
public:
	unsigned char flags;	// 0xc8: 8 with the connection to other computers (test in 0x792f0)
	int unk_cc[2];
	int sid;	// 0xd4: number of the server, the `s=' of a search (use in 0xe70e0)
	void *unk_d8[3];	// members up to world: prism3d/entity_proc.h and srv.h
	vptrlist_t unk_e4[33];
	bmem_manager unk_378;
	vdatalist_t unk_38c;
	bmem_manager unk_39c;
	vptrlist_t unk_3b0[2];
	float unk_3d8;
	void *unk_3dc;
	world_e *world;	// 0x3e0: the map of the server (stored at 0xee2c8); name ours
	bmem_manager object_mm;	// 0x3e4: nodes of the lists of objects of the sectors (use in 0xed7b2); name ours
	char unk_3f8[128];
	unsigned char field_478_0 : 1;	// 0x478: cleared for the world behind a skylink (0x113855)
};

// Existence and name inferred: the time goes through the FPU in 0x1b700, 0xc1870, 0xc4c30, where the member itself is copied in two words.
inline double entity_t::get_time() const { return server->loc_time; }
// Same for the frame time: 0x18470, 0x3ad90, 0x3c050.
inline double entity_t::get_tdelta() const { return server->loc_tdelta; }

#include "game/api.h"

typedef unsigned int uint;

// Inline in the original: the defaults of rect properties are stored member by member in the initialisers.
// Bodies inferred from the inlined copies.
// Class property records: the chain continues with the last record of the base class.
#define ME_OPS(T, C, D) me_##T##_get, me_##T##_set, me_gen_remove, me_gen_insert, me_gen_realloc, me_##T##_diff_orig, me_##C##_constr, me_##D##_destr, me_##T##_bstore, me_##T##_brestore
#define ME_GROUP \
	(unsigned int (*)(const void *, evalue_def_t *, unsigned int, char *, unsigned int))me_invalid_call, (bool (*)(void *, evalue_def_t *, unsigned int, const char *))me_invalid_call, \
	(void (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, (bool (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, \
	(void (*)(void *, evalue_def_t *, unsigned int))me_invalid_call, (bool (*)(const void *, evalue_def_t *, unsigned int))me_invalid_call, \
	(void (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, (void (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, \
	(void (*)(void *, evalue_def_t *, unsigned int, void *, long (*)(void *, const void *, unsigned int)))me_invalid_call, \
	(void (*)(void *, evalue_def_t *, unsigned int, void *, long (*)(void *, void *, unsigned int)))me_invalid_call
#define ME_BOOL    ME_OPS(bool, gen, gen)
#define ME_INT     ME_OPS(int, gen, gen)
#define ME_U32     ME_OPS(u32, gen, gen)
#define ME_REAL    ME_OPS(real, gen, gen)
#define ME_POINT   ME_OPS(point, gen, gen)
#define ME_RECT    ME_OPS(rect, gen, gen)
#define ME_STRING  ME_OPS(string, string, gen)
#define ME_DSTRING ME_OPS(dstring, dstring, dstring)

#endif
