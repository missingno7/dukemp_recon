// Initialisers of the accessor fields of evalue_def_t. Same macros as in entity/evalue.h (see there).
#ifndef ME_OPS_H
#define ME_OPS_H
#include "p3/p3_evalue.h"
// The ten accessors of a value kind (our macro names; every record in duke_base uses one of these eight sets).
#define ME_OPS(T, C, D) me_##T##_get, me_##T##_set, me_gen_remove, me_gen_insert, me_gen_realloc, me_##T##_diff_orig, me_##C##_constr, me_##D##_destr, me_##T##_bstore, me_##T##_brestore
// ET_STRUCT records only group other records (extra lists their names), so every accessor is the trap function.
#define ME_GROUP (unsigned int (*)(const void *, evalue_def_t *, unsigned int, char *, unsigned int))me_invalid_call, (bool (*)(void *, evalue_def_t *, unsigned int, const char *))me_invalid_call, \
    (void (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, (bool (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, (void (*)(void *, evalue_def_t *, unsigned int))me_invalid_call, \
    (bool (*)(const void *, evalue_def_t *, unsigned int))me_invalid_call, (void (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, (void (*)(void *, evalue_def_t *, unsigned int, unsigned int))me_invalid_call, \
    (void (*)(void *, evalue_def_t *, unsigned int, void *, long (*)(void *, const void *, unsigned int)))me_invalid_call, (void (*)(void *, evalue_def_t *, unsigned int, void *, long (*)(void *, void *, unsigned int)))me_invalid_call
#define ME_BOOL    ME_OPS(bool, gen, gen)
#define ME_INT     ME_OPS(int, gen, gen)
#define ME_U32     ME_OPS(u32, gen, gen)
#define ME_REAL    ME_OPS(real, gen, gen)
#define ME_POINT   ME_OPS(point, gen, gen)
#define ME_RECT    ME_OPS(rect, gen, gen)
#define ME_STRING  ME_OPS(string, string, gen)
#define ME_DSTRING ME_OPS(dstring, dstring, dstring)
#define ME_UNSIGNED ME_OPS(unsigned, gen, gen)
#endif
